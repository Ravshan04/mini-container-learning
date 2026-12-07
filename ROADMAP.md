# Roadmap

Maqsad: Linux container runtime qanday ishlashini bosqichma-bosqich o‘rganish va o‘quv uchun kichik runtime qurish. Bu reja Docker’ning barcha funksiyalarini takrorlash yoki production uchun sandbox tayyorlash va’dasi emas.

## 0-bosqich — Linux poydevori · Bajarildi

- Linux/WSL2 muhitida C dasturini build va run qilish.
- User namespace va rootless uid mapping’ni ko‘rish.
- UTS namespace’da hostname ajratilishini tekshirish.
- PID namespace’da yangi jarayon PID 1 bo‘lishini tushunish.
- cgroup v2 controller’lari va systemd delegation’ni ajratish.

Yakun: namespace’lar ko‘rinishni izolyatsiya qiladi; cgroup’lar resurslarni boshqaradi; chroot filesystem root’ini o‘zgartiradi.

## 1-bosqich — Minimal container · Bajarildi

- Statik BusyBox rootfs tayyorlash.
- UTS, PID, mount, network va cgroup namespace’larini yaratish.
- Mount propagation’ni private qilish, chroot va proc mount.
- cgroup v2’da memory.max=64 MiB va pids.max=16 qo‘yish.
- Container jarayonini cgroup’ga joylashtirishdan oldin gate pipe bilan kutdirish.
- cgroup2’ni namespace ichida read-only ko‘rsatish.
- no_new_privs o‘rnatish va container ichidan tekshirish.
- Host eth0 container ichida ko‘rinmasligini tasdiqlash.
- Komandani argumentlari bilan ishga tushirish.

Yakun: BusyBox buyrug‘i alohida filesystem, process, network ko‘rinishi va cgroup resurs limitlari bilan ishlaydi.

## 2-bosqich — Jarayon hayot sikli · Davom etmoqda

Bajarildi:

- minibox SIGINT va SIGTERM’ni PID namespace ichidagi asosiy child’ga uzatadi.
- waitpid() EINTR’da qayta urinadi.
- Child’ning odatiy exit code’i va signal bilan tugash holati launcher’dan qaytariladi.
- Ikki terminaldan SIGTERM yuborib, PID 1 shell’ining trap bilan chiqishi amalda tekshirildi.
- PID 1 bo‘lgan sleep signalni o‘zi tutmasa tugamasligi kuzatildi.

Qolgan ishlar:

- PID 1 vazifalari: orphan child’larni reap qilish.
- Stop timeout va majburiy kill.
- Xato holatlarida cgroup, mount va child process’larni tozalash.

Tayyor deb hisoblash mezonlari:

- Shell yoki dastur tugagach, cgroup bo‘shab scope yopiladi.
- Ctrl+C/SIGTERM’dan keyin orphan process qolmaydi.
- Chroot/mount yoki exec xatosida ham cleanup ishlaydi.

## 3-bosqich — Capability va syscall cheklovlari · Rejada

O‘rganish:

- CAP_SYS_ADMIN kabi keraksiz capability’larni bounding, permitted, effective va inheritable set’lardan olib tashlash.
- Buyruq uchun zarur minimal capability’larni alohida tanlash.
- Seccomp filter bilan kerak bo‘lmagan syscall’larni bloklash.
- no_new_privs, capability drop va seccomp tartibini tushunish.
- Root filesystem va mount’larni iloji boricha read-only qilish.

Tayyor deb hisoblash mezonlari:

- Container jarayoni kutilgan minimal capability’largagina ega.
- Belgilangan syscall’lar seccomp orqali rad qilinadi.
- Har bir cheklov uchun ijobiy va salbiy sinov bor.

## 4-bosqich — Rootfs va image qatlamlari · Rejada

O‘rganish:

- Tar archive’dan rootfs unpack qilish.
- Archive path traversal va maxsus fayllarni ehtiyotkor boshqarish.
- Image metadata, tag va digest tushunchalari.
- Read-only lower layer va writable upper layer.
- OverlayFS mount, copy-up va cleanup.

Tayyor deb hisoblash mezonlari:

- Rootfs’ni tarball’dan qayta yaratish mumkin.
- Bitta image’ni takroriy container’larda ulash mumkin.
- Container’ning writable layer’i image layer’ini o‘zgartirmaydi.

## 5-bosqich — Tarmoq · Rejada

O‘rganish:

- Network namespace ichida loopback’ni yoqish.
- Veth juftligi yaratib host va container tomonlarini ulash.
- Bridge, IP manzil, route, DNS va NAT.
- Port forwarding va tarmoq cleanup.
- WSL2 hamda native Linux farqlarini qayd qilish.

Tayyor deb hisoblash mezonlari:

- Container boshqa container bilan aloqa qila oladi.
- Kerak bo‘lsa tashqi tarmoqqa chiqadi.
- Container o‘chirilgach veth va namespace resurslari tozalanadi.

## 6-bosqich — CLI va konfiguratsiya · Rejada

O‘rganish:

- run, list, inspect, stop va remove buyruqlari.
- --memory, --pids, --hostname, --rootfs kabi parametrlar.
- Container ID va holatni saqlash.
- Xatolarni aniq qaytarish va help matni.
- Konfiguratsiyani JSON faylga ajratish.

Tayyor deb hisoblash mezonlari:

- Bir nechta container’ni mustaqil ishga tushirish va to‘xtatish mumkin.
- CLI limitlarni va komandani aniq uzatadi.
- Har bir container’ning holati va loglari aniqlanadi.

## 7-bosqich — Takrorlanuvchi tekshiruvlar · Rejada

- Namespace ichidagi PID/hostname/mount/network ko‘rinishini tekshirish.
- memory.max va pids.max amalda ishlashini tekshirish.
- Capability va seccomp natijalarini tekshirish.
- Signal, timeout, xato va cleanup holatlarini sinash.
- WSL2 va native Linux’da natijalarni taqqoslash.

## O‘rganish chegarasi

Hozirgi loyiha ta’limiy prototip. Namespaces, chroot va no_new_privs’ning o‘zi production xavfsizlik chegarasi emas. Ishonchsiz workload’larni ishga tushirishga mo‘ljallanmagan.
