# Kodni bosqichma-bosqich o‘qish

Bu hujjat dars davomida yozilgan haqiqiy source fayllarni izohlaydi. To‘liq, kompilyatsiya qilinadigan kod tegishli C fayllarida; quyidagi parchalar o‘sha kodning asosiy qismlarini ko‘rsatadi.

## Fayllar xaritasi

| Fayl | Vazifasi |
| --- | --- |
| [hello.c](../hello.c) | C build/run uchun eng kichik dastur |
| [utsbox.c](../utsbox.c) | UTS namespace va hostname |
| [pidbox.c](../pidbox.c) | PID namespace, fork va parent wait |
| [minibox.c](../minibox.c) | Asosiy namespace va chroot launcher |
| [cgsetup.c](../cgsetup.c) | cgroup v2 limitlari va minibox’ni cgroup’ga kiritish |
| [cgroup-demo.sh](../cgroup-demo.sh) | cgroup v2’ni shell’dan qo‘lda ko‘rsatish |
| [prepare-rootfs.sh](../scripts/prepare-rootfs.sh) | BusyBox root filesystem tayyorlash |

## 1. C dasturini build qilish

hello.c puts() bilan bitta satr chiqaradi. Bu bosqichda namespace yo‘q; maqsad GCC’dan foydalana olish:

~~~bash
gcc -Wall -Wextra -o hello hello.c
./hello
~~~

## 2. UTS namespace

utsbox.c avval yangi UTS namespace ochadi, so‘ng hostname’ni o‘zgartiradi:

~~~c
if (unshare(CLONE_NEWUTS) == -1) {
    perror("unshare");
    return EXIT_FAILURE;
}

const char *name = "mini-box";
if (sethostname(name, strlen(name)) == -1) {
    perror("sethostname");
    return EXIT_FAILURE;
}
~~~

UTS namespace ichidagi hostname o‘zgaradi; host hostname’i o‘zgarishsiz qoladi. Dastur oxirida execlp() hostname buyrug‘ini ishga tushiradi.

WSL’da oddiy foydalanuvchiga user namespace kerak bo‘lgani uchun mashq shunday ishga tushirildi:

~~~bash
unshare --user --map-root-user ./utsbox
~~~

## 3. PID namespace

pidbox.c CLONE_NEWPID so‘raydi. Bu chaqiruvning o‘zi joriy jarayonni yangi PID namespace ichiga ko‘chirmaydi. Shuning uchun dastur fork() qiladi:

~~~c
if (unshare(CLONE_NEWUTS | CLONE_NEWPID) == -1) {
    perror("unshare");
    return EXIT_FAILURE;
}

pid_t child = fork();
~~~

Bola namespace ichida getpid() orqali 1 oladi. Ota esa shu bolani host namespace’dagi PID raqami bilan ko‘radi va waitpid() bilan tugashini kutadi.

## 4. Root filesystem va chroot

busybox-static rootfs ichiga ko‘chirilib, minimal kataloglar yaratildi:

~~~bash
mkdir -p rootfs/bin rootfs/proc rootfs/sys/fs/cgroup
cp "$(command -v busybox)" rootfs/bin/busybox
~~~

Qo‘lda ko‘rish uchun:

~~~bash
unshare --user --map-root-user chroot rootfs /bin/busybox sh
~~~

chroot() jarayonning path root’ini almashtiradi. U o‘zi to‘liq sandbox emas; keyingi mount va namespace sozlamalari ham kerak.

## 5. Asosiy launcher: minibox.c

minibox.c UTS, PID, mount, network va cgroup namespace’larini so‘raydi:

~~~c
unshare(CLONE_NEWUTS | CLONE_NEWPID | CLONE_NEWNS |
        CLONE_NEWNET | CLONE_NEWCGROUP)
~~~

Mount o‘zgarishlari tashqariga tarqalmasligi uchun propagation private qilinadi:

~~~c
mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL)
~~~

Hostname o‘rnatilgach, fork() qilinadi. Bola PID namespace ichida PID 1 bo‘ladi; u rootfs’ga chroot() qilib, / ga chdir() qiladi. So‘ng:

- /proc mount qilinadi, shunda ps va /proc/1/status ko‘rinadi.
- cgroup2 /sys/fs/cgroup’ga read-only mount qilinadi.
- prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) yoqiladi.
- Argument berilmagan bo‘lsa /bin/busybox sh, berilgan bo‘lsa ko‘rsatilgan dastur execv() bilan ishga tushadi.

minibox’ning komandani tanlash qismi:

~~~c
char *default_args[] = { "/bin/busybox", "sh", NULL };
char **command = argc > 1 ? &argv[1] : default_args;

execv(command[0], command);
~~~

no_new_privs yangi execve() orqali privilege orttirishni cheklaydi. Bu joriy capability set’larini bo‘shatmaydi; capability drop va seccomp keyingi ishlar.

## 6. Cgroup v2: cgsetup.c

cgsetup.c systemd bergan delegated scope yo‘lini /proc/self/cgroup’dan topadi. manager cgroup yaratib launcher’ni u yerga ko‘chiradi; shundan keyin memory va pids controller’larini ota scope’da yoqadi. Bu tartib cgroup v2’dagi internal-process qoidasiga mos.

box cgroup’iga quyidagi limitlar yoziladi:

~~~c
write_text(path, "67108864\n");  /* memory.max: 64 MiB */
write_text(path, "16\n");        /* pids.max: 16 */
~~~

cgsetup bola jarayonni gate pipe’da kutdiradi. Parent bola PID’ini box/cgroup.procs’ga yozadi, keyin pipe’ni ochadi. Shundan keyin bola minibox’ni execv() qiladi. Demak, workload ish boshlashidan oldin cgroup limiti qo‘llangan bo‘ladi.

Ishga tushirish:

~~~bash
systemd-run --user --scope --expand-environment=no --property=Delegate=yes -- \
  unshare --user --map-root-user ./cgsetup /bin/busybox sh
~~~

Bitta buyruq misoli:

~~~bash
systemd-run --user --scope --expand-environment=no --property=Delegate=yes -- \
  unshare --user --map-root-user ./cgsetup /bin/busybox hostname
~~~

## 7. Shell’dan cgroup’ni ko‘rish

cgroup-demo.sh C launcher’dagi cgroup amallarini kichik shell mashqi sifatida ko‘rsatadi:

1. O‘zini manager cgroup’iga ko‘chiradi.
2. +memory +pids’ni yoqadi.
3. box yaratib memory.max va pids.max o‘rnatadi.
4. sleep jarayonini box/cgroup.procs’ga ko‘chiradi.
5. O‘qilgan qiymatlarni chiqaradi.

## 8. Rootfs tayyorlash skripti

scripts/prepare-rootfs.sh busybox’ni topadi, kerakli kataloglarni yaratadi va binary’ni rootfs/bin/busybox’ga o‘rnatadi. rootfs/ Git’ga kiritilmaydi; har bir o‘rganuvchi o‘z Linux muhitida tayyorlaydi.

~~~bash
sudo apt install build-essential util-linux busybox-static
make
./scripts/prepare-rootfs.sh
~~~

## 9. Natijalarni tekshirish

Interaktiv shell ichida:

~~~sh
/bin/busybox hostname
/bin/busybox cat /proc/self/cgroup
/bin/busybox cat /sys/fs/cgroup/memory.max
/bin/busybox cat /sys/fs/cgroup/pids.max
/bin/busybox cat /proc/net/dev
/bin/busybox grep '^NoNewPrivs:' /proc/1/status
~~~

Dars davomida kuzatilgan natijalar:

- hostname mini-box;
- /proc/self/cgroup ichida 0::/;
- memory.max — 67108864;
- pids.max — 16;
- network namespace’da host eth0 yo‘q, faqat lo;
- NoNewPrivs: 1.

## Hali yozilmagan kod

Quyidagilar hozir source’da yo‘q; ular ROADMAP.md’da keyingi bosqich sifatida turadi:

- capability set’larini kamaytirish;
- seccomp syscall filter;
- PID 1 child reaping va to‘liq cleanup;
- veth, bridge, NAT va port forwarding;
- image/layer unpack va OverlayFS.
## 10. Signal forwarding va child status

minibox.c global container_child_pid qiymatida namespace ichidagi child’ning PID’ini saqlaydi. sigaction() bilan o‘rnatilgan handler SIGINT yoki SIGTERM kelganda kill(child, signal_number) chaqiradi. Signal handler ichida ishlatiladigan kill() async-signal-safe.

Ota jarayon waitpid()ni EINTR bo‘lsa qayta chaqiradi. WIFEXITED(status) holatida WEXITSTATUS(status) to‘g‘ridan-to‘g‘ri qaytariladi; WIFSIGNALED(status) holatida 128 + WTERMSIG(status) qaytariladi. Shunday qilib oddiy exit code’ga sun’iy 128 qo‘shilmaydi.

Sinovda PID 1 sifatida BusyBox shell ishga tushirilib, trap "exit 0" TERM orqali SIGTERM qabul qilindi. Ikkinchi terminaldan host ko‘rinishidagi minibox PID’iga kill -TERM yuborilgach, shell va launcher 0 exit code bilan tugadi. Oddiy sleep PID 1 bo‘lib turganida signal standart amal bilan qabul qilinmagani ham ko‘rildi; PID 1 uchun signalni tutadigan handler zarur.

Bu hali to‘liq init emas: orphan jarayonlarni reap qilish, stop timeout va resurslarni barcha xato yo‘llarida tozalash keyingi ishlar.