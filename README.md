<div align="center" style="background-color: #0d1117; padding: 20px; border-radius: 8px;">

<video src="Starlogoo.gif" width="500" alt="Star Logo">

# Star

<p>
  <img src="https://img.shields.io/badge/License-GNU_GPL_v3-blue?style=flat-square">
  <img src="https://img.shields.io/badge/C++-00599C?style=flat-square&logo=c%2B%2B&logoColor=white">
</p>

<p><a href="https://usmancyber66.github.io/ProjectStar/"><strong>▶ Try Star in your browser</strong></a></p>

</div>

---

Star is a compiled programming language aiming to achieve the syntax of Python and the speed of C++. Star uses C++ to translate clean Python-like code into optimized C++, bridging Python and C++.

## Why Star?

Star transpiles very quickly to C++.Often hitting times below one second Your cleanly written python-like code is transpiled to C++ in 3 phases:
1. **Source Code**: Your clean-syntax Star code
2. **Tokenization**: Tokenization splits your code into small keywords and symbols such as '(' is LPAREN
3. **Transpiling/Parsing**: The tokenized code is now parsed by functions and transpiled to C++.

### Advantages Star has because of transpiling to C++ instead of LLVM IR

Because Star transpiles to C++ instead of LLVM IR, it gains many advantages:
* LLVM or CLang is not required
* Only your native compiler or a g++ build is required
* The C++ is more readable and portable
* Easier to transpile to and to read from too.


### Try it out!

Clone the repository and try it out yourself with
```bash
git clone https://github.com/UsmanCyber66/ProjectStar
```
## Example Code

Below is an example of the simple Star syntax for your reference:

```star
define greet(name) {  # This is a comment
    print(var"hello!<name>!")  var"" is the Star equivalent to Python's fstring
}
```

## Web Playground

`web/` holds a browser playground: type Star code in a text box and see the program's output and the generated C++. The compiler runs in the page as WebAssembly. To build it you need [Emscripten](https://emscripten.org):

```sh
./web/build.sh      # produces web/star.js
```

A live build is at **https://sirmick.github.io/ProjectStar/**, deployed by `.github/workflows/PAGES.yaml` on every push to `main`. To run it locally, open `web/index.html` in a browser (no server needed). `starimport`/`cppimport` aren't available in the playground, since there's no file system there.
