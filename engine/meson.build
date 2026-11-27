project(
  'pada',
  'c',
  version: '0.1.0',
  license: 'Apache-2.0',
  meson_version: '>=1.0',
  default_options: [
    'c_std=c17',
    'warning_level=3',
    'buildtype=debugoptimized',
  ],
)

cc = meson.get_compiler('c')

add_project_arguments('-D_POSIX_C_SOURCE=200809L', language: 'c')

sqlite = dependency('sqlite3')
icu = [dependency('icu-uc'), dependency('icu-i18n')]
threads = dependency('threads')
dl = cc.find_library('dl', required: false)
math = cc.find_library('m', required: false)

miniaudio_args = ['-DMA_NO_ENCODING', '-DMA_NO_GENERATION']
miniaudio_include = include_directories('third_party/miniaudio', is_system: true)

miniaudio = static_library(
  'miniaudio',
  'third_party/miniaudio/miniaudio.c',
  c_args: miniaudio_args + ['-w', '-D_DEFAULT_SOURCE'],
  gnu_symbol_visibility: 'hidden',
  pic: true,
)

include = include_directories('include')
dependencies = [sqlite, icu, threads, dl, math]

pada_static = static_library(
  'pada_static',
  [
    'src/status.c',
    'src/text.c',
    'src/fold.c',
    'src/distance.c',
    'src/dictionary.c',
    'src/entry.c',
    'src/search.c',
    'src/audio.c',
  ],
  c_args: miniaudio_args,
  include_directories: [include, miniaudio_include],
  dependencies: dependencies,
  gnu_symbol_visibility: 'hidden',
  pic: true,
)

shared_library(
  'pada',
  link_whole: [pada_static, miniaudio],
  dependencies: dependencies,
  install: true,
)

foreach name : ['text', 'distance', 'dictionary', 'entry', 'search', 'audio']
  test(
    name,
    executable(
      'test_' + name,
      'tests/test_' + name + '.c',
      c_args: miniaudio_args,
      include_directories: [include, include_directories('src', 'tests')],
      link_with: [pada_static, miniaudio],
      dependencies: dependencies,
    ),
  )
endforeach
