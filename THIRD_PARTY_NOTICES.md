# Third party notices

`xscene` is under the [MIT license](LICENSE). It links, without modifying them:

| Component | License | Used for |
| --------- | ------- | -------- |
| [libutils](https://github.com/TsukiNi22/libutils) | MIT, algorithms CC BY-NC-SA 4.0 | base library |
| [libx](https://github.com/TsukiNi22/libx) | MIT | shared parts of the x applications |
| [Qt 6](https://www.qt.io) | LGPL-3.0, linked as shared libraries | window and tray |
| [nlohmann/json](https://github.com/nlohmann/json) | MIT | JSON output |
| [toml++](https://github.com/marzer/tomlplusplus) | MIT | scene and settings files |
| [OpenSSL](https://www.openssl.org) | Apache-2.0 | required by the libutils headers |

The Windows zip carries the DLLs of `xscene.exe`, unmodified, from the MinGW packages of Fedora:

| Component | License |
| --------- | ------- |
| Qt 6 | LGPL-3.0 |
| GCC runtime | GPL-3.0, runtime library exception |
| mingw-w64 | ZPL-2.1 and others |
| OpenSSL | Apache-2.0 |
| libraries Qt loads | each under its own |
