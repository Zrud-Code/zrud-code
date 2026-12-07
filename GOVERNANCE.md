# Zrud Code Governance

## Decision Structure

Technical decisions for Zrud Code are made through an **RFC (Request for Comments)** process, inspired by Rust and React.

### RFC Flow

1. **Proposal**: Contributor creates an issue with label `rfc` in `rfcs/`
2. **Discussion**: Community discusses the proposal for at least 14 days
3. **Vote**: Core team votes (majority vote, 2/3 for major changes)
4. **Implementation**: If approved, the feature is implemented and merged
5. **Stabilization**: Feature is marked as stable after being used in production for at least 3 months

### Core Team

| Role | Responsibility |
|------|---------------|
| BDFL (Benevolent Dictator For Life) | Final decision on disputes |
| Compiler Lead | Compiler architecture and codegen |
| Stdlib Lead | Standard library design |
| Tooling Lead | CLI, LSP, formatter, VS Code extension |
| Docs Lead | Documentation and book |

### RFC Directory

RFC proposals are stored in the `rfcs/` directory. Each RFC should include:

- Title and abstract
- Motivation and problem statement
- Detailed design
- Drawbacks and alternatives
- Unresolved questions

## License

MIT License. See [LICENSE](LICENSE) for details.
