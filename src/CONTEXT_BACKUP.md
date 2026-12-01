# ProjectStar Context & Conversation Log

## Date
2026-11-26

## Working Directory
`/mnt/c/Usman/ProjectStar/src`

---

## 1. Initial Problem
The user noticed that running `star starerr.star` on a file with multiple errors only printed a single error and exited:
```
usman@LAPTOP-5FL2VP2E:/mnt/c/Usman/ProjectStar/src$ cat starerr.star
print(y)
=12
usman@LAPTOP-5FL2VP2E:/mnt/c/Usman/ProjectStar/src$ star starerr.star
Runtime Error: Variable 'y' does not exist on line 1
```

---

## 2. Root Cause Analysis
1. **Direct `throw runtime_error(...)`**:
   The parser and expression evaluator threw exceptions (`throw runtime_error(...)`) on the first syntax or runtime error encountered.
2. **Top-level `try ... catch`**:
   In `star.cpp`, the entire token-parsing loop was wrapped in a single `try ... catch` block:
   ```cpp
   try {
       while (token_index < tokens.size() && current(tokens).type != TokenType::EOF_TOKEN) {
           parse_statement(tokens, body_code, header_code, "    ");
       }
   } catch (const exception& e) {
       cerr << e.what() << endl;
       return 1;
   }
   ```
   When `print(y)` on line 1 was evaluated, `y` was not in `memory`, which threw a `runtime_error`. This immediately aborted the loop, jumped to `catch`, printed the single error, and exited.
3. **Dead Error State (`has_error`)**:
   `bool has_error = false;` existed in `starfuncs.cpp`, but it was never set to `true` anywhere in the codebase. It was only checked once in `PrintStatement` (`if (!has_error)`), making it effectively unused.

---

## 3. Work Done & Modifications

The user requested an `error()` function in `starfuncs.cpp` that logs the line and message, sets `has_error = true`, and recovers/skips to the next statement rather than aborting immediately via `throw`.

### Changes attempted:
1. **Added `error()` signature and implementation in `starfuncs.cpp`**:
   - Needs `const vector<Token>& tokens` passed into `error()` so it can inspect and advance `token_index` past the error to the next statement/semicolon/newline.
   - Collects messages into a `vector<string> error_messages`.
   - Sets `has_error = true`.
2. **Replaced `throw runtime_error(...)` calls in `starfuncs.cpp`**:
   - Replaced several `throw` statements with calls to `error(...)`.
3. **Modified `star.cpp`**:
   - Added `error_messages.clear()` at the start.
   - At the end of the parse loop, if `has_error` is true, prints all collected `error_messages` and returns 1.

---

## 4. Current State & Pending Compilation Fixes

When compiling `g++ star.cpp tokenizer.cpp starfuncs.cpp -o Star -lm -std=c++17`:
* Note that `star.cpp` already `#include "tokenizer.cpp"` and `#include "starfuncs.cpp"` directly (lines 11-12 of `star.cpp`), so it should be compiled simply as:
  ```bash
  g++ -std=c++17 star.cpp -o Star
  ```
* In `starfuncs.cpp`:
  1. `error(int line, const string& msg)` needs access to `tokens`. Either pass `const vector<Token>& tokens` to `error(int line, const string& msg, const vector<Token>& tokens)` or make token synchronization happen at the statement recovery level.
  2. In `tier1_expr`, `cur` was used inside division-by-zero checks (`error(cur.line, ...)`), but `cur` was not declared in that scope (the token was `current(tokens)` or `op`).
  3. `primary_expr` needs to return a dummy value (e.g. `0.0`) when an error is logged, to avoid control reaching the end of a non-void function.
