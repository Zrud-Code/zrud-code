# Kontribusi untuk Zrud Code

Terima kasih atas minat Anda berkontribusi pada Zrud Code! Kami menyambut kontribusi dari komunitas global, baik dari pemula maupun senior engineer.

## 📋 Cara Berkontribusi

### 1. Fork dan Clone
```bash
git clone https://github.com/Zrud-Code/zrud-code.git
cd zrud-code
git checkout -b fitur/nama-fitur-anda
```

### 2. Buat Issue Terlebih Dahulu
Sebelum menulis kode, buat issue untuk mendiskusikan fitur atau bug yang ingin Anda perbaiki. Ini membantu menghindari duplikasi pekerjaan.

### 3. Standar Penulisan Kode
- C++: Ikuti Google C++ Style Guide, gunakan `clang-format`
- Zrud Code: Gunakan `zrud fmt` (akan tersedia di Fase 3)
- Semua file harus memiliki komentar yang jelas dan dokumentasi

### 4. Test
Sebelum pull request, pastikan:
```bash
cmake --build build --config Release --parallel
./build/zrudc examples/hello.zrud /tmp/hello
/tmp/hello
```

### 5. Pull Request
- Buat PR ke branch `main`
- Isi template PR yang tersedia di `.github/PULL_REQUEST_TEMPLATE.md`
- Pastikan semua CI check lulus (GitHub Actions akan otomatis menjalankan test di 3 OS)

## 🏷️ Label Issue

| Label | Keterangan |
|-------|------------|
| `good first issue` | Cocok untuk kontributor baru |
| `bug` | Laporan bug |
| `enhancement` | Fitur baru atau perbaikan |
| `documentation` | Perbaikan dokumentasi |
| `compiler` | Perubahan pada compiler |
| `stdlib` | Perubahan pada standard library |

## 👥 Tim Inti

Tim inti Zrud Code mengambil keputusan teknis melalui proses RFC (lihat `rfcs/`).

---

Baca juga: [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md), [GOVERNANCE.md](GOVERNANCE.md), [SECURITY.md](SECURITY.md)
