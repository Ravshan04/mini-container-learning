# Mini Container Lab

Linux konteynerining asosiy mexanizmlarini o‘rganish uchun kichik C loyihasi. Bu Docker’ning to‘liq nusxasi ham, ishonchsiz kod uchun xavfsiz sandbox ham emas. Maqsad — kernel namespace’lari, chroot, cgroup v2 va jarayon ishga tushirish tartibini amalda ko‘rish.

## Hozir ishlaydigan qismlar

- UTS namespace: konteyner ichidagi hostname mini-box.
- PID namespace: konteyner shell’i PID 1 bo‘lib ko‘rinadi.
- Mount namespace: mount o‘zgarishlari ajratilgan.
- Network namespace: host eth0 konteyner ichida ko‘rinmaydi; hozircha faqat lo bor, internet sozlanmagan.
- Cgroup v2: memory.max=67108864 (64 MiB), pids.max=16.
- Cgroup namespace: konteyner ichida cgroup ildizi / ko‘rinadi; cgroup2 read-only mount qilingan.
- Root filesystem: statik BusyBox bilan chroot.
- no_new_privs: konteyner jarayonida NoNewPrivs: 1.
- cgsetup buyruq va argumentlarni miniboxga uzatadi; gate pipe bola jarayonni cgroup’ga biriktirilguncha kutdiradi.

## Muhit

Sinov muhiti: Ubuntu 24.04 WSL2, Linux kernel 6.6, GCC 13, cgroup v2, systemd user manager va busybox-static.

Kerakli shartlar:

- Linux kernel; WSL2 ham bo‘ladi.
- GCC, make, util-linux (unshare).
- cgroup v2 hamda ishlayotgan systemd --user.
- busybox-static.
- systemd user scope uchun Delegate=yes va cpu, memory, pids controller’lariga ruxsat.

## Tayyorlash va build

~~~bash
sudo apt install build-essential util-linux busybox-static
make
./scripts/prepare-rootfs.sh
~~~

rootfs/ katalogi mahalliy tayyorlanadi va Git’ga kiritilmaydi.

## Ishga tushirish

Interaktiv shell:

~~~bash
systemd-run --user --scope --expand-environment=no --property=Delegate=yes -- \
  unshare --user --map-root-user ./cgsetup /bin/busybox sh
~~~

Bitta buyruq:

~~~bash
systemd-run --user --scope --expand-environment=no --property=Delegate=yes -- \
  unshare --user --map-root-user ./cgsetup /bin/busybox hostname
~~~

Interaktiv shell ichida tekshirish:

~~~sh
/bin/busybox hostname
/bin/busybox cat /proc/self/cgroup
/bin/busybox cat /sys/fs/cgroup/memory.max
/bin/busybox cat /sys/fs/cgroup/pids.max
/bin/busybox cat /proc/net/dev
/bin/busybox grep '^NoNewPrivs:' /proc/1/status
~~~

Kutilgan natijalar: hostname mini-box; cgroup yo‘li 0::/; xotira 67108864; jarayonlar limiti 16; tarmoq ro‘yxatida lo; NoNewPrivs: 1.

## O‘rganish rejasi

Bosqichlar va yakuniy mezonlar: [ROADMAP.md](ROADMAP.md).

## Kod bo‘yicha qo‘llanma

Bosqichma-bosqich izoh va manba kodlarga havolalar: [docs/CODE_WALKTHROUGH.md](docs/CODE_WALKTHROUGH.md).

## Komponentlar

- hello.c, utsbox.c, pidbox.c — alohida mexanizmlarni o‘rganuvchi dastlabki mashqlar.
- minibox.c — namespaces, mount’lar, chroot va command exec.
- cgsetup.c — systemd delegated cgroup’dan manager/box guruhlarini yaratish, limitlarni yozish va miniboxni box’ga ulash.
- cgroup-demo.sh — cgroup v2’ni shell’dan qo‘lda sinash.
- docs/LEARNING_LOG.md — darslarning ketma-ketligi va natijalar.
- scripts/prepare-rootfs.sh — BusyBox rootfs tayyorlash.

## Chegaralar va keyingi ishlar

Hozir konteynerda PID 1’ga SIGINT/SIGTERM forwarding bor. veth, bridge, NAT, image/layer formati, seccomp profili, to‘liq capability drop, orphan child reaping va xato holatlaridagi to‘liq cleanup hali yo‘q. no_new_privs va namespace’lar yakka holda xavfsizlik kafolati bermaydi. Faqat o‘zingiz yaratgan, zararsiz o‘quv buyruqlarida sinang.