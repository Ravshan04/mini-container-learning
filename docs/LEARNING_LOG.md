# O‘rganish jurnali

Bu jurnal terminalda bajarilgan mashqlarni qayta tiklash uchun. Buyruqlar loyiha katalogida (~/mini-container) bajariladi.

## 1. Linux muhitini aniqlash

~~~bash
uname -a
id
~~~

Sinov muhiti WSL2 Ubuntu, x86_64 va oddiy foydalanuvchi (non-root user) bo‘ldi. Loyiha Windows-mounted drive o‘rniga Linux filesystem’dagi ~/mini-container ichida yuritildi.

## 2. Namespace’larni shell’dan ko‘rish

User namespace ichida PID namespace:

~~~bash
unshare --user --map-root-user --pid --fork --mount-proc ps -o pid,comm
~~~

Natijada namespace ichidagi jarayon PID 1 ko‘rindi. unshare(CLONE_NEWPID)dan keyin yaratilgan bola jarayon yangi PID namespace’ga kiradi.

UTS namespace:

~~~bash
hostname
unshare --user --map-root-user --uts sh -c 'hostname mini-box; hostname'
hostname
~~~

Ichkarida mini-box, hostda esa hostning dastlabki nomi qoldi.

## 3. Root filesystem va chroot

BusyBox statik nusxasi rootfs ichiga ko‘chirildi:

~~~bash
mkdir -p rootfs/bin rootfs/proc rootfs/sys/fs/cgroup
cp "$(command -v busybox)" rootfs/bin/busybox
unshare --user --map-root-user chroot rootfs /bin/busybox sh
~~~

Ichkarida pwd / chiqdi. chroot path root’ini o‘zgartiradi; o‘zi mustaqil xavfsizlik sandbox’i emas.

## 4. C launcher: UTS, PID va mount

utsbox.c UTS namespace yaratib sethostname() chaqiradi. pidbox.c PID namespace yaratib fork() qiladi; bola PID 1, ota esa host PID’ni ko‘radi.

minibox.c keyin UTS, PID, mount, network va cgroup namespace’larni yaratadigan, mount propagation’ni private qiladigan, rootfsga chroot qiladigan launcher bo‘ldi. PID namespace uchun yana bola jarayon ishlatiladi. U /procni namespace ichida mount qiladi.

## 5. Cgroup v2 va systemd delegatsiyasi

/proc/self/cgroup 0::/init.scope ko‘rsatdi. /sys/fs/cgroup/init.scope root’ga tegishli va foydalanuvchi uchun yozilmaydi; u yerga bevosita yozilmadi.

systemd user manager ishlayotganini tekshirgach, vaqtinchalik delegated scope yaratildi:

~~~bash
systemd-run --user --scope --property=Delegate=yes --property=MemoryMax=128M -- true
~~~

memory.max qiymati scope ichida 134217728 bo‘lib ko‘rindi.

Cgroup v2 shell mashqi cgroup-demo.shda:

- process o‘zini manager cgroup’iga ko‘chirdi;
- ota scope’da memory va pids controller’larini yoqdi;
- box cgroup’ini yaratdi;
- memory.max=67108864, pids.max=16 o‘rnatdi;
- sleep child’ni box/cgroup.procs orqali ko‘chirdi.

cgsetup.c shu amallarni C’dan qiladi. Gate pipe child’ni boxga ko‘chirish tugamaguncha kutdiradi, so‘ng miniboxni execv() bilan ishga tushiradi.

Ishga tushirish shakli:

~~~bash
systemd-run --user --scope --expand-environment=no --property=Delegate=yes -- \
  unshare --user --map-root-user ./cgsetup /bin/busybox sh
~~~

Konteyner ichida quyidagilar tasdiqlandi:

~~~text
/proc/self/cgroup         -> 0::/
/sys/fs/cgroup/memory.max -> 67108864
/sys/fs/cgroup/pids.max   -> 16
~~~

## 6. Network namespace

CLONE_NEWNET qo‘shilgach, host /proc/net/devda lo va eth0, konteynerda esa faqat lo ko‘rindi. Veth, bridge va NAT hali sozlanmagan, shuning uchun konteynerning tashqi tarmog‘i yo‘q.

## 7. Cgroup namespace va read-only cgroup2

CLONE_NEWCGROUP qo‘shildi. Rootfs ichida /sys/fs/cgroup mount nuqtasi yaratilib, cgroup2 read-only mount qilindi. Konteyner ichida:

~~~text
/proc/self/cgroup -> 0::/
memory.max         -> 67108864
pids.max           -> 16
~~~

## 8. no_new_privs

Mount va namespace sozlashlaridan keyin, execv()dan oldin:

~~~c
prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0);
~~~

chaqirildi. /proc/1/statusdan NoNewPrivs: 1 tasdiqlandi. Bu yangi privilege’larni exec orqali olishni cheklaydi; capability set’larini o‘zi bo‘shatmaydi.

## Source code bo‘yicha keyingi o‘qish

Har bir C fayli nimani bajarayotgani va kod oqimi CODE_WALKTHROUGH.md’da tushuntirilgan. To‘liq source fayllar repoda alohida saqlanadi.

## Keyingi bosqichlar

- Capability’larni bounding, permitted, effective, inheritable set’laridan olib tashlash.
- PID 1 signal forwarding, child reaping va cleanup.
- Seccomp syscall filtri.
- Tarmoq: veth/bridge/NAT yoki rootless user-mode network.
- OCI image/layer unpack va OverlayFS.
- CLI argument parsing, error cleanup va regressiya sinovlari.
## 9. Signal uzatish va exit code

minibox.c ota jarayoni SIGINT va SIGTERM uchun sigaction() handler o‘rnatadi. Handler signalni PID namespace ichidagi bola jarayoniga kill() bilan uzatadi. Ota waitpid() bilan bolani kutadi; EINTR bo‘lsa kutishni qayta boshlaydi. Bola odatiy exit code bilan tugasa shu kodni, signal bilan tugasa 128 + signal raqamini qaytaradi.

Sinovda ikki terminal ishlatildi. Birinchi terminalda PID 1 signalni tutadigan BusyBox shell ishga tushirildi:

~~~bash
systemd-run --user --scope --expand-environment=no --property=Delegate=yes -- \
  unshare --user --map-root-user ./cgsetup \
  /bin/busybox sh -c 'trap "exit 0" TERM; while :; do sleep 1; done'
~~~

Ikkinchi terminalda pgrep -a minibox orqali jarayon topilib, uning PID’iga SIGTERM yuborildi:

~~~bash
kill -TERM <minibox-pid>
~~~

Shell trap orqali 0 exit code bilan chiqdi; systemd-run ham 0 qaytargani tekshirildi. Dastlab to‘g‘ridan-to‘g‘ri /bin/busybox sleep 300 bilan qilingan urinishda PID 1 signalni standart usulda qabul qilmadi. Bu PID 1 uchun signal handler yoki signalni tutadigan init/shell kerakligini ko‘rsatdi.

Bu hozircha SIGINT/SIGTERM forwarding va asosiy child’ni kutishni ko‘rsatadi. Orphan jarayonlarni reap qilish, timeout, majburiy kill va xato holatlaridagi to‘liq cleanup hali qilinmagan.