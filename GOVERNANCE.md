# Tata Kelola Zrud Code

## Struktur Keputusan

Keputusan teknis untuk Zrud Code diambil melalui proses **RFC (Request for Comments)**, terinspirasi dari Rust dan React.

### Alur RFC

1. **Proposal**: Kontributor buat issue dengan label `rfc` di `rfcs/`
2. **Diskusi**: Komunitas mendiskusikan proposal selama minimal 14 hari
3. **Vote**: Tim inti melakukan voting (majority vote, 2/3 untuk perubahan besar)
4. **Implementasi**: Jika disetujui, fitur diimplementasikan dan di-merge
5. **Stabilisasi**: Fitur ditandai sebagai stable setelah digunakan dalam produksi minimal 3 bulan

### Tim Inti

| Peran | Tanggung Jawab |
|-------|---------------|
| BDFL (Benevolent Dictator For Life) | Keputusan akhir pada persaingan |
| Compiler Lead | Arsitektur compiler dan codegen |
| Stdlib Lead | Standard library design |
| DX Lead | CLI, LSP, dan developer experience |
| Security Lead | Keamanan compiler dan memory safety |

### Versi Bahasa

Zrud Code mengikuti [Semantic Versioning](https://semver.org) (SemVer):
- **Major**: Perubahan breaking (sintaks, API)
- **Minor**: Fitur baru (backward compatible)
- **Patch**: Perbaikan bug (backward compatible)

---

## 📄 Lisensi

Distribusi di bawah [MIT License](LICENSE).
