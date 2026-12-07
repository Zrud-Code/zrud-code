# Kebijakan Keamanan Zrud Code

## Versi yang Didukung

| Versi | Status | Dukungan Keamanan |
|-------|--------|-------------------|
| 1.0.x | ✅ Stabil | Aktif |
| < 1.0 | ❌ Tidak didukung | Tidak ada |

## Melaporkan Kerentanan

Jika Anda menemukan kerentanan keamanan pada compiler Zrud Code, standard library, atau tooling, silakan laporkan melalui:

1. **Email**: security@zrud-code.org (jika tersedia)
2. **GitHub Security Advisories**: Buat draft security advisory di repository ini
3. **Jangan** buat issue publik untuk kerentanan keamanan

## Proses Penanganan

1. Laporan akan ditanggapi dalam **48 jam**
2. Tim keamanan akan menilai kerentanan dalam **7 hari**
3. Patch akan dikembangkan dan diuji dalam **14 hari**
4. Rilis patch akan dilakukan segera setelah verifikasi

## Memory Safety

Zrud Code dirancang untuk memory safety tanpa Garbage Collector:
- Tidak ada implicit type coercion
- Pointer mentah (`*u8`, `*void`) hanya dalam blok `unsafe`
- Manajemen memori deterministik seperti Zig
- Tipe `Result<T, E>` untuk penanganan error yang eksplisit

## Vulnerability Disclosure

Kami mengikuti [ISO 29147](https://www.iso.org/standard/75290.html) untuk vulnerability disclosure.

---

© 2026 Zrud Code Organization
