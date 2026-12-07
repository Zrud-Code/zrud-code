---
name: Bug Report
about: Laporkan bug pada compiler atau standard library Zrud Code
title: "[BUG] "
labels: ["bug", "triage"]
assignees: ""
---

## Deskripsi Bug
Jelaskan secara jelas dan ringkas apa yang terjadi.

## Langkah untuk Mereproduksi
1. Buat file `test.zrud` dengan isi:
   ```zrud
   fn main() -> void {
       print("test");
   }
   ```
2. Jalankan: `zrudc test.zrud -o test_bin`
3. Jalankan: `./test_bin`
4. Lihat error

## Perilaku yang Diharapkan
Jelaskan apa yang seharusnya terjadi.

## Perilaku yang Sebenarnya
Jelaskan apa yang sebenarnya terjadi, sertakan pesan error lengkap.

## Lingkungan
- OS: [mis. Ubuntu 22.04, Windows 11, macOS Sonoma]
- Versi Zrud Code: [mis. v1.0.0]
- Cara instalasi: [mis. build dari sumber, binary release]

## Contoh Kode Minimal
Sertakan kode `.zrud` minimal yang memicu bug.

## Konteks Tambahan
Tambahkan konteks lain yang relevan.
