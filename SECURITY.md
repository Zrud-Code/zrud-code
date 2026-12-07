# Zrud Code Security Policy

## Supported Versions

| Version | Status | Security Support |
|---------|--------|------------------|
| 1.0.x | ✅ Stable | Active |
| < 1.0 | ❌ Not supported | None |

## Reporting a Vulnerability

If you find a security vulnerability in the Zrud Code compiler, standard library, or tooling, please report it through:

1. **Email**: security@zrud-code.org (if available)
2. **GitHub Security Advisories**: Create a draft security advisory in this repository
3. **Do NOT** create a public issue for security vulnerabilities

## Handling Process

1. Reports will be responded to within **48 hours**
2. The security team will investigate and confirm the vulnerability
3. A fix will be developed and tested
4. A security advisory will be published with CVE assignment (if applicable)
5. The fix will be released in a patch version

## Disclosure Policy

We follow coordinated disclosure. Vulnerabilities will not be publicly disclosed until a fix is available and users have had reasonable time to update.

## Scope

This security policy covers:
- Zrud Code compiler (`zrudc`)
- Standard library (`std/`)
- Tooling (`zrud-lsp`, `zrud-fmt`, VS Code extension)
- CI/CD pipelines

## License

MIT License. See [LICENSE](LICENSE) for details.
