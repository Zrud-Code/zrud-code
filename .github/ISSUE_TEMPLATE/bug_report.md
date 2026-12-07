---
name: Bug Report
about: Report a bug on Zrud Code compiler or standard library
title: "[BUG] "
labels: ["bug", "triage"]
assignees: ""
---

## Bug Description

Describe clearly and concisely what happens.

## Steps to Reproduce

1. Create a file `test.zrud` with content:
   ```zrud
   fn main() -> void {
       print("test");
   }
   ```
2. Run: `zrudc test.zrud -o test_bin`
3. Run: `./test_bin`
4. See error

## Expected Behavior

Describe what should happen.

## Actual Behavior

Describe what actually happens, including full error message.

## Environment

- OS: [e.g. Ubuntu 22.04, Windows 11, macOS Sonoma]
- Zrud Code Version: [e.g. v1.0.0]
- Installation method: [e.g. build from source, binary release]

## Minimal Code Example

Include minimal `.zrud` code that triggers the bug.

## Additional Context

Add any other relevant context.
