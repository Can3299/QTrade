# `exit-code` — Process Exit Codes

## Purpose

Provides named constants for process exit codes used across the project. This crate has zero dependencies and is the simplest in the workspace.

---

## Constants

```rust
pub static SUCCESSFUL: i32 = 0;
pub static USER_INPUT: i32 = 1;
```

| Constant | Value | When used |
|----------|-------|-----------|
| `SUCCESSFUL` | 0 | Normal program termination |
| `USER_INPUT` | 1 | Invalid user input (e.g. bad `LOG_LEVEL`) |

**Usage:**

```rust
use exit_code;

fn main() {
    // ...
    std::process::exit(exit_code::SUCCESSFUL);
}
```

Currently these constants are not imported in any binary — `S_Backtest.rs` uses `Box<dyn Error>` and lets the runtime set the exit code implicitly. They are available for future use in the real-trading and future-test binaries.

---

## Tests

- `test_exit_code_successful` — asserts `SUCCESSFUL == 0`
- `test_exit_code_user_input` — asserts `USER_INPUT == 1`
