# Halftone FFGL untuk Resolume

Plugin efek FFGL (file `.dll`) untuk Resolume Arena/Avenue yang mengubah gambar atau **solid color** menjadi pola **halftone** (titik). DLL di-build otomatis di GitHub Actions, tanpa perlu install Visual Studio.

## Cara pakai (dari nol)

1. Buat repo baru di GitHub, mis. `ffgl-halftone`.
2. Upload seluruh isi folder ini ke repo (termasuk folder `.github`).
3. Buka tab **Actions**. Workflow *Build Halftone FFGL* jalan otomatis setiap push. Bisa juga dijalankan manual lewat **Run workflow**.
4. Setelah hijau, buka run tersebut lalu download artifact **Halftone-FFGL-x64** (isinya `Halftone.dll`).
5. Taruh `Halftone.dll` di:
   `Documents\Resolume Arena\Extra Effects`
6. Restart Resolume. Efek **Halftone** muncul di tab Effects.

Mau DLL muncul di halaman Releases? Buat tag, misalnya `git tag v1.0 && git push origin v1.0`.

## Pakai di solid color

1. Tambah **Solid Color** (tab Sources) ke clip.
2. Tambah efek **Halftone** ke clip itu.
3. Karena solid color itu rata, semua titik berukuran sama. Naikkan **Ramp Amount** supaya muncul gradasi ukuran titik, lalu putar arahnya dengan **Ramp Angle**.

## Parameter

| Parameter | Fungsi |
|---|---|
| Dot Size | Ukuran sel grid, sekitar 4 sampai 128 px |
| Angle | Rotasi grid (0 sampai 180°, default 45°) |
| Softness | Kehalusan tepi titik |
| Gain | Pengali kecerahan, menentukan titik jadi besar atau kecil |
| Invert | Balik: area gelap jadi titik besar |
| Source Color | On: titik berwarna sama dengan input. Off: pakai Dot Color |
| Dot Color (RGB) | Warna titik saat Source Color off |
| BG Color (RGB) | Warna latar di antara titik |
| Ramp Amount | Seberapa kuat gradasi bawaan dipakai (untuk solid color) |
| Ramp Angle | Arah gradasi bawaan |
| Mix | 0 = gambar asli, 1 = halftone penuh |

Dot Size dihitung dalam pixel, jadi tampilannya ikut resolusi output komposisi.

## Struktur repo

```
.github/workflows/build.yml     Workflow build (Windows x64, Release)
plugin/Halftone/Halftone.cpp    Kode plugin + shader GLSL
plugin/Halftone/Halftone.h
plugin/Halftone/Halftone.vcxproj  Project Visual Studio
```

Saat build, workflow mengambil SDK resmi `resolume/ffgl` (di-pin ke satu commit), menyalin plugin ke dalamnya, lalu memanggil MSBuild.

## Mengubah tampilan efek

Semua logika visual ada di `_fragmentShaderCode` di `Halftone.cpp`. Edit, commit, dan push. DLL baru akan di-build otomatis.

## Build lokal (opsional)

1. Clone `https://github.com/resolume/ffgl` (ke commit yang sama dengan di `build.yml`).
2. Salin `plugin/Halftone/Halftone.cpp` dan `Halftone.h` ke `source/plugins/Halftone/`, serta `Halftone.vcxproj` ke `build/windows/`.
3. Buka `Halftone.vcxproj` di Visual Studio 2022, pilih **Release | x64**, lalu Build.
   Hasilnya di `binaries/x64/Release/Halftone.dll`.

## Troubleshooting

- **Efek tidak muncul di Resolume**: pastikan DLL x64 dan ada di `Extra Effects`. Restart Resolume. Cek juga Resolume Preferences → Video → folder Extra Effects.
- **Build gagal di Actions**: buka log langkah *Build*. Kalau ada error versi toolset, pastikan runner memakai `windows-latest` dan parameter `PlatformToolset=v143`.
- **Layar hitam**: cek log Resolume (Help → Open log). Plugin menulis log saat efek dibuat.
