# Mauna Pada

## About

Dictionary editor for linguists. Mauna Pada keeps one dictionary in one file. An entry has a lemma, spelling and pronunciation variants, IPA transcription, attached audio, a part of speech, a grammar note and a list of meanings. The engine is written in C, the interface in Flutter. The application runs on Linux.

## Dependencies

- C17 compiler, Meson 1.0 or newer, Ninja
- SQLite 3
- ICU (`icu-uc`, `icu-i18n`)
- Flutter 3.41 or newer with the Linux desktop requirements
- Dart packages `mauna`, `ffi` and `file_selector` from pub.dev

miniaudio 0.11.26 is included in `engine/third_party`.

## Build

Engine and its tests:

```sh
meson setup engine/build engine
meson compile -C engine/build
meson test -C engine/build
```

Application:

```sh
cd app
flutter pub get
flutter build linux
```

The Linux build compiles the engine with Meson and copies `libpada.so` into the bundle. `flutter run -d linux` starts the application. A dictionary path can be passed as the first argument of the built binary.

The application tests load `engine/build/libpada.so`, so build the engine first:

```sh
cd app
flutter test
```

`PADA_LIBRARY` sets another library path for the tests.

## Search

Search covers lemmas and the written forms of variants. Results are ordered by the kind of match: exact, normalized, prefix, substring, then fuzzy by edit distance.

The normalized form ignores letter case, combining diacritics of the Latin, Greek, Cyrillic, Hebrew and Arabic scripts, format characters and repeated spaces. Vowel signs of other scripts are kept. As a consequence, `й` matches `и`.

Some letters have no decomposition and are replaced by a table in `engine/src/fold.c`, for example `ŋ` by `ng`, `ɔ` by `o` and `ʃ` by `sh`. Apostrophe-like characters are treated as `'`.

A query shorter than 3 characters has no fuzzy matches. Queries of 3 to 5 characters allow 1 edit, longer queries allow 2. A swap of two adjacent characters counts as 1 edit.

An empty query lists all entries in the Unicode root collation order.

## Window

On Linux the system window frame is off and the toolbar is also the title bar. Dragging the title moves the window, a double click maximizes it, the edges and corners resize it. Closing the window with unsaved changes asks to save, discard or cancel. The window operations go through the `mauna_pada/window` method channel in `app/linux/runner/window_channel.cc`.

Dictionary and entry actions are in the `File` menu. Without an open dictionary the start screen offers to create or open one.

## Dictionary file

A `.pada` file is an SQLite database. All text is UTF-8 in Normalization Form C. Audio is stored inside the file, so a dictionary can be copied as a single file. WAV, MP3 and FLAC files up to 32 MiB can be attached. Audio that no entry uses is removed when the dictionary is closed.

## Keyboard

| Keys | Action |
|---|---|
| Ctrl+Shift+N | New dictionary |
| Ctrl+O | Open a dictionary |
| Ctrl+N | New entry |
| Ctrl+S | Save the entry |
| Ctrl+F | Search |
| Up, Down in the search field | Previous or next entry |

## Acknowledgments

- ICU, <https://icu.unicode.org>
- SQLite, <https://sqlite.org>
- miniaudio by David Reid, <https://miniaud.io>, public domain or MIT-0
- Inter by Rasmus Andersson, SIL Open Font License 1.1, see `app/fonts/Inter-OFL.txt`
- `mauna`

## Documentation

- Engine API: [engine/include/pada.h](engine/include/pada.h)

## License

Apache License 2.0. See [LICENSE](LICENSE).
