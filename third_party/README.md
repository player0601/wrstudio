# third_party

| folder | version | license | modified |
|---|---|---|---|
| `pawn/` | Pawn 4.1.7222 (compuphase/pawn) | Apache 2.0 (`pawn/LICENSE`) | yes — see `../modding/wramx/licenses/NOTICE.txt`; the source archive ships only `amx/`, `compiler/`, `include/`, `linux/` |
| `scintilla/` | Scintilla 5.5.2 | HPND (`scintilla/License.txt`) | no |
| `lexilla/` | Lexilla 5.5.4 | HPND (`lexilla/License.txt`) | no |

Scintilla and Lexilla are not in the source archive (unmodified, ~26 MB).
On Windows, unpack them where the main README.md says and run `modding\studio\build.ps1`.

To build WR Studio, unpack the official 5.5.2 / 5.5.4 releases into
`scintilla/` and `lexilla/`; `make -C ../modding build/WRStudio.exe` builds
their static libraries with MinGW (`bin/libscintilla.a`, `bin/liblexilla.a`)
if they are missing.
