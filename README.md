# True Focus Mode — MHGU

![True Focus Mode](banner.png)

[Bahasa Indonesia](#bahasa-indonesia) · [English](#english)

---

## Bahasa Indonesia

Mod plugin (.nro) untuk **Monster Hunter Generations Ultimate 1.4.0** yang menambahkan *Focus Mode*: hunter mengarah ke kamera atau ke part monster yang dipilih.

### Fitur
- Focus manual (tahan/toggle) dan Instant Focus
- Focus ke monster terpilih (Target Cam): Head, Body, atau Tail
- Penanda part, ikon part, dan notifikasi FOCUS
- Bantuan bidik senjata jarak jauh (vertikal dan horizontal)
- Dodge (B) tidak tertarik ke monster
- Menu pengaturan di dalam game (Purple-lib)

### Kebutuhan
- MHGU 1.4.0 (MHGU Recomp atau loader yang mendukung plugin Forge)
- Forge
- Purple-lib (untuk menu)

### Pemasangan
Salin `.nro` ke folder plugin mod, misalnya `mods/<nama-mod>/romfs/nativeNX/plugins/`, lalu aktifkan Purple-lib.

### Build
```
pip install ziglang
sh build.sh
```
Di Android (Termux):
```
pkg install zig python
Z=zig sh build.sh
```
Hasil: `focus_mode_merged_src.nro`.

### Cara pakai focus monster
1. Pilih monster dengan tombol Target Cam.
2. Set **Focus Direction** ke **Monster**.
3. Aktifkan focus dengan tombol Manual Focus.

### Penjelasan menu
| Menu | Pilihan (default) | Fungsi |
|---|---|---|
| Focus Direction | Camera / Monster (**Camera**) | Menghadap arah kamera atau monster terpilih |
| Manual Focus | On / Off (**On**) | Mengaktifkan focus manual |
| Manual Focus Button | ZL, ZR, L, R (**ZL**) | Tombol focus manual |
| Manual Focus Mode | Hold / Toggle (**Hold**) | Ditahan, atau sekali tekan on/off |
| Instant Focus | On / Off (**On**) | Focus sesaat (durasi default 1 detik). Otomatis off di mode Monster |
| Instant Focus Button | L / ZL (**L**) | Tombol Instant Focus |
| Part: Target | Body, Head, Tail (**Body**) | Part yang dituju |
| Part: Switch Button | Off, L3, R3, L + Dpad Kiri/Kanan (**L + Dpad**) | Ganti part |
| Part Icon: Display | Auto Hide / Always (**Auto Hide**) | Kapan ikon part tampil |
| Part Icon: X / Y | 1–100 (**50 / 12**) | Posisi ikon |
| Part Icon: Size | 10–100% (**100%**) | Ukuran ikon |
| Crosshair: Show | On / Off (**On**) | Crosshair; di mode Monster menempel di part |
| Crosshair: Style | Plus / Circle (**Plus**) | Bentuk |
| Crosshair: Size | 50–200% (**100%**) | Ukuran |
| Crosshair: Color | Cream, Red, Orange, Yellow, Green, Cyan, Blue, Purple (**Cream**) | Warna |
| Crosshair: Opacity | 10–100% (**100%**) | Transparansi |
| Gunner: Vertical Aim | On / Off (**On**) | Bidikan naik/turun ke part |
| Gunner: Aim Lock | Free On Input / Always (**Free**) | Free: menggeser bidikan melepas kuncian |
| Gunner: R-Hold Lock | On / Off (**On**) | Kunci kamera saat R ditahan |
| Gunner: Vertical Adjust | -10 sampai +10 (**0**) | Koreksi atas/bawah (derajat) |
| Gunner: Horizontal Adjust | -10 sampai +10 (**0**) | Koreksi kiri/kanan (derajat) |
| Gunner: D-Pad Adjust | On / Off (**On**) | Ubah koreksi lewat D-pad |
| Notice: Show | On / Off (**On**) | Notifikasi FOCUS. Kuning = tidak ada target |
| Notice: X / Y | 1–100 (**50 / 3**) | Posisi notifikasi |
| Notice: Size | 10–100% (**100%**) | Ukuran notifikasi |

Menu Crosshair bergantung pada Manual Focus. Pengaturan tersimpan di `savedata:/focus_mode_merged.ini`.

### Kontrol
| Tombol | Fungsi |
|---|---|
| L + D-pad Kiri/Kanan | Ganti part |
| D-pad | Koreksi bidikan (senjata ranged, diam, tidak membidik) |
| B | Dodge bebas dari focus; kembali saat X, A, R, atau diam |
| R ditahan + analog (ranged) | Bergerak bebas |

Senjata ranged baru dikenali setelah **membidik sekali**.

### Keterbatasan
- Posisi Head dan Tail **diperkirakan** dari kerangka monster, bisa meleset pada monster tertentu.
- Jika bidikan **terlalu tinggi atau rendah** dari part yang dilock, kalibrasi dengan **D-pad Atas/Bawah** saat hunter diam dan tidak membidik (khusus senjata jarak jauh, setelah pernah membidik sekali). Ini mengoreksi arah bidikan, bukan posisi penanda lock.
- Tembakan bowgun setelah bergerak saat membidik dengan R ditahan **masih bisa meleset**.
- Bow dan bowgun belum bisa dibedakan sepenuhnya.
- Tanpa mode bidik, arah panah/peluru tidak naik atau turun.
- Fungsi asli D-pad dan L tidak diblokir.

### Kredit
- Implementasi Part Lock Focus Mode: aquesblaze
- True Focus Mode (mod dasar): Moching Ramon (FB)
- Metode membaca target monster: [hafidzmaulana/MHGURecomp-FocusCamera](https://github.com/hafidzmaulana/MHGURecomp-FocusCamera) (MIT, lihat `THIRD_PARTY_LICENSE`)
- Riset memori game: [MHGURecomp](https://github.com/morerokk/MHGURecomp)
- Menu: Purple-lib

Mod penggemar tidak resmi, tidak berafiliasi dengan Capcom atau Nintendo.

---

## English

A plugin mod (.nro) for **Monster Hunter Generations Ultimate 1.4.0** that adds a *Focus Mode*: the hunter faces the camera or a chosen monster part.

### Features
- Manual (hold/toggle) and Instant Focus
- Focus on the Target Cam monster: Head, Body or Tail
- Part marker, part icons and a FOCUS notice
- Ranged aim assist (vertical and horizontal)
- Dodging (B) is not pulled toward the monster
- In-game settings menu (Purple-lib)

### Requirements
- MHGU 1.4.0 (MHGU Recomp or a loader that runs Forge plugins)
- Forge
- Purple-lib (for the menu)

### Install
Copy the `.nro` into your mod's plugin folder, for example `mods/<mod-name>/romfs/nativeNX/plugins/`, and enable Purple-lib.

### Build
```
pip install ziglang
sh build.sh
```
On Android (Termux):
```
pkg install zig python
Z=zig sh build.sh
```
Output: `focus_mode_merged_src.nro`.

### Using monster focus
1. Select a monster with the Target Cam button.
2. Set **Focus Direction** to **Monster**.
3. Activate focus with the Manual Focus button.

### Menu
| Setting | Choices (default) | What it does |
|---|---|---|
| Focus Direction | Camera / Monster (**Camera**) | Face the camera or the selected monster |
| Manual Focus | On / Off (**On**) | Enables manual focus |
| Manual Focus Button | ZL, ZR, L, R (**ZL**) | Button for manual focus |
| Manual Focus Mode | Hold / Toggle (**Hold**) | Hold, or press once for on/off |
| Instant Focus | On / Off (**On**) | Short focus (1 s by default). Off in Monster mode |
| Instant Focus Button | L / ZL (**L**) | Button for Instant Focus |
| Part: Target | Body, Head, Tail (**Body**) | Part to face |
| Part: Switch Button | Off, L3, R3, L + Left/Right D-pad (**L + D-pad**) | Changes part |
| Part Icon: Display | Auto Hide / Always (**Auto Hide**) | When the part icons show |
| Part Icon: X / Y | 1–100 (**50 / 12**) | Icon position |
| Part Icon: Size | 10–100% (**100%**) | Icon size |
| Crosshair: Show | On / Off (**On**) | Crosshair; sits on the part in Monster mode |
| Crosshair: Style | Plus / Circle (**Plus**) | Shape |
| Crosshair: Size | 50–200% (**100%**) | Size |
| Crosshair: Color | Cream, Red, Orange, Yellow, Green, Cyan, Blue, Purple (**Cream**) | Color |
| Crosshair: Opacity | 10–100% (**100%**) | Opacity |
| Gunner: Vertical Aim | On / Off (**On**) | Tilts the aim up/down to the part |
| Gunner: Aim Lock | Free On Input / Always (**Free**) | Free: moving the aim releases the lock |
| Gunner: R-Hold Lock | On / Off (**On**) | Locks the camera while R is held |
| Gunner: Vertical Adjust | -10 to +10 (**0**) | Up/down correction (degrees) |
| Gunner: Horizontal Adjust | -10 to +10 (**0**) | Left/right correction (degrees) |
| Gunner: D-Pad Adjust | On / Off (**On**) | Change corrections with the D-pad |
| Notice: Show | On / Off (**On**) | FOCUS notice. Yellow = no target |
| Notice: X / Y | 1–100 (**50 / 3**) | Notice position |
| Notice: Size | 10–100% (**100%**) | Notice size |

Crosshair settings depend on Manual Focus. Settings are saved to `savedata:/focus_mode_merged.ini`.

### Controls
| Input | Action |
|---|---|
| L + D-pad Left/Right | Change part |
| D-pad | Aim correction (ranged weapon, standing, not aiming) |
| B | Dodge free of focus; returns on X, A, R or when idle |
| Hold R + stick (ranged) | Move freely |

A ranged weapon is recognised after you **aim with it once**.

### Known limitations
- Head and Tail positions are **estimated** from the monster skeleton and may be off on some monsters.
- If your aim is **too high or too low** for the locked part, calibrate it with **D-pad Up/Down** while the hunter is standing still and not aiming (ranged weapons only, after aiming once). This corrects the aim, not the position of the lock marker.
- Bowgun shots can **still miss** after moving while aiming with R held.
- Bow and bowgun are not fully told apart.
- Outside aim mode, shots are not tilted up or down.
- The game's own D-pad and L functions are not blocked.

### Credits
- Part Lock Focus Mode implementation: aquesblaze
- True Focus Mode (base mod): Moching Ramon (FB)
- Monster target method: [hafidzmaulana/MHGURecomp-FocusCamera](https://github.com/hafidzmaulana/MHGURecomp-FocusCamera) (MIT, see `THIRD_PARTY_LICENSE`)
- Game memory research: [MHGURecomp](https://github.com/morerokk/MHGURecomp)
- Menu: Purple-lib

Unofficial fan mod, not affiliated with Capcom or Nintendo.
