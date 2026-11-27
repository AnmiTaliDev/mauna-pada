import 'dart:ffi';

import 'package:ffi/ffi.dart';

final class NativeDictionary extends Opaque {}

final class NativeVariant extends Struct {
  @Int32()
  external int kind;

  external Pointer<Utf8> text;

  external Pointer<Utf8> ipa;

  external Pointer<Utf8> label;

  @Int64()
  external int audioId;

  external Pointer<Utf8> audioName;
}

final class NativeEntry extends Struct {
  @Int64()
  external int id;

  external Pointer<Utf8> lemma;

  external Pointer<Utf8> ipa;

  external Pointer<Utf8> partOfSpeech;

  external Pointer<Utf8> grammar;

  @Int64()
  external int audioId;

  external Pointer<Utf8> audioName;

  external Pointer<NativeVariant> variants;

  @Size()
  external int variantCount;

  external Pointer<Pointer<Utf8>> glosses;

  @Size()
  external int glossCount;
}

final class NativeHit extends Struct {
  @Int64()
  external int entryId;

  external Pointer<Utf8> lemma;

  external Pointer<Utf8> matched;

  @Int32()
  external int match;

  @Int32()
  external int distance;
}

final class NativeResults extends Struct {
  external Pointer<NativeHit> hits;

  @Size()
  external int count;

  @Size()
  external int total;
}

class PadaBindings {
  PadaBindings(DynamicLibrary library)
    : statusText = library
          .lookupFunction<
            Pointer<Utf8> Function(Int32),
            Pointer<Utf8> Function(int)
          >('pada_status_text'),
      open = library
          .lookupFunction<
            Int32 Function(
              Pointer<Utf8>,
              Int32,
              Pointer<Pointer<NativeDictionary>>,
            ),
            int Function(Pointer<Utf8>, int, Pointer<Pointer<NativeDictionary>>)
          >('pada_open'),
      close = library
          .lookupFunction<
            Void Function(Pointer<NativeDictionary>),
            void Function(Pointer<NativeDictionary>)
          >('pada_close'),
      entryLoad = library
          .lookupFunction<
            Int32 Function(
              Pointer<NativeDictionary>,
              Int64,
              Pointer<Pointer<NativeEntry>>,
            ),
            int Function(
              Pointer<NativeDictionary>,
              int,
              Pointer<Pointer<NativeEntry>>,
            )
          >('pada_entry_load'),
      entrySave = library
          .lookupFunction<
            Int32 Function(
              Pointer<NativeDictionary>,
              Pointer<NativeEntry>,
              Pointer<Int64>,
            ),
            int Function(
              Pointer<NativeDictionary>,
              Pointer<NativeEntry>,
              Pointer<Int64>,
            )
          >('pada_entry_save'),
      entryDelete = library
          .lookupFunction<
            Int32 Function(Pointer<NativeDictionary>, Int64),
            int Function(Pointer<NativeDictionary>, int)
          >('pada_entry_delete'),
      entryFree = library
          .lookupFunction<
            Void Function(Pointer<NativeEntry>),
            void Function(Pointer<NativeEntry>)
          >('pada_entry_free'),
      search = library
          .lookupFunction<
            Int32 Function(
              Pointer<NativeDictionary>,
              Pointer<Utf8>,
              Size,
              Pointer<Pointer<NativeResults>>,
            ),
            int Function(
              Pointer<NativeDictionary>,
              Pointer<Utf8>,
              int,
              Pointer<Pointer<NativeResults>>,
            )
          >('pada_search'),
      resultsFree = library
          .lookupFunction<
            Void Function(Pointer<NativeResults>),
            void Function(Pointer<NativeResults>)
          >('pada_results_free'),
      audioImport = library
          .lookupFunction<
            Int32 Function(
              Pointer<NativeDictionary>,
              Pointer<Utf8>,
              Pointer<Int64>,
            ),
            int Function(
              Pointer<NativeDictionary>,
              Pointer<Utf8>,
              Pointer<Int64>,
            )
          >('pada_audio_import'),
      audioPlay = library
          .lookupFunction<
            Int32 Function(Pointer<NativeDictionary>, Int64),
            int Function(Pointer<NativeDictionary>, int)
          >('pada_audio_play'),
      audioStop = library
          .lookupFunction<
            Void Function(Pointer<NativeDictionary>),
            void Function(Pointer<NativeDictionary>)
          >('pada_audio_stop');

  final Pointer<Utf8> Function(int) statusText;
  final int Function(Pointer<Utf8>, int, Pointer<Pointer<NativeDictionary>>)
  open;
  final void Function(Pointer<NativeDictionary>) close;
  final int Function(
    Pointer<NativeDictionary>,
    int,
    Pointer<Pointer<NativeEntry>>,
  )
  entryLoad;
  final int Function(
    Pointer<NativeDictionary>,
    Pointer<NativeEntry>,
    Pointer<Int64>,
  )
  entrySave;
  final int Function(Pointer<NativeDictionary>, int) entryDelete;
  final void Function(Pointer<NativeEntry>) entryFree;
  final int Function(
    Pointer<NativeDictionary>,
    Pointer<Utf8>,
    int,
    Pointer<Pointer<NativeResults>>,
  )
  search;
  final void Function(Pointer<NativeResults>) resultsFree;
  final int Function(Pointer<NativeDictionary>, Pointer<Utf8>, Pointer<Int64>)
  audioImport;
  final int Function(Pointer<NativeDictionary>, int) audioPlay;
  final void Function(Pointer<NativeDictionary>) audioStop;
}
