import 'dart:ffi';
import 'dart:io';

import 'package:ffi/ffi.dart';

import 'bindings.dart';
import 'models.dart';

const int _unlimited = 0x7fffffff;

class PadaException implements Exception {
  const PadaException(this.message);

  final String message;

  @override
  String toString() => message;
}

String bundledLibraryPath() {
  final String directory = File(Platform.resolvedExecutable).parent.path;
  return '$directory/lib/libpada.so';
}

class Dictionary {
  Dictionary._(this._bindings, this._handle, this.path);

  factory Dictionary.open(
    PadaBindings bindings,
    String path, {
    bool create = false,
  }) {
    return using((Arena arena) {
      final Pointer<Pointer<NativeDictionary>> out = arena();
      final int status = bindings.open(
        path.toNativeUtf8(allocator: arena),
        create ? 1 : 0,
        out,
      );
      _check(bindings, status);
      return Dictionary._(bindings, out.value, path);
    });
  }

  final PadaBindings _bindings;

  Pointer<NativeDictionary> _handle;

  final String path;

  static void _check(PadaBindings bindings, int status) {
    if (status != 0) {
      throw PadaException(bindings.statusText(status).toDartString());
    }
  }

  Pointer<NativeDictionary> get _open {
    if (_handle == nullptr) {
      throw const PadaException('the dictionary is closed');
    }
    return _handle;
  }

  void close() {
    if (_handle != nullptr) {
      _bindings.close(_handle);
      _handle = nullptr;
    }
  }

  List<SearchHit> search(String query) {
    return using((Arena arena) {
      final Pointer<Pointer<NativeResults>> out = arena();
      _check(
        _bindings,
        _bindings.search(
          _open,
          query.toNativeUtf8(allocator: arena),
          _unlimited,
          out,
        ),
      );
      final NativeResults results = out.value.ref;
      final List<SearchHit> hits = List<SearchHit>.generate(results.count, (
        int index,
      ) {
        final NativeHit hit = (results.hits + index).ref;
        return SearchHit(
          entryId: hit.entryId,
          lemma: hit.lemma.toDartString(),
          matched: hit.matched.toDartString(),
          match: MatchKind.values[hit.match],
          distance: hit.distance,
        );
      });
      _bindings.resultsFree(out.value);
      return hits;
    });
  }

  Entry load(int id) {
    return using((Arena arena) {
      final Pointer<Pointer<NativeEntry>> out = arena();
      _check(_bindings, _bindings.entryLoad(_open, id, out));
      final Entry entry = _readEntry(out.value.ref);
      _bindings.entryFree(out.value);
      return entry;
    });
  }

  int save(Entry entry) {
    return using((Arena arena) {
      final Pointer<Int64> id = arena();
      _check(
        _bindings,
        _bindings.entrySave(_open, _writeEntry(entry, arena), id),
      );
      return id.value;
    });
  }

  void delete(int id) {
    _check(_bindings, _bindings.entryDelete(_open, id));
  }

  AudioClip importAudio(String file) {
    return using((Arena arena) {
      final Pointer<Int64> id = arena();
      _check(
        _bindings,
        _bindings.audioImport(_open, file.toNativeUtf8(allocator: arena), id),
      );
      return AudioClip(id: id.value, name: file.split('/').last);
    });
  }

  void play(AudioClip clip) {
    _check(_bindings, _bindings.audioPlay(_open, clip.id));
  }

  void stop() {
    _bindings.audioStop(_open);
  }
}

AudioClip? _readAudio(int id, Pointer<Utf8> name) {
  return id == 0 ? null : AudioClip(id: id, name: name.toDartString());
}

Variant _readVariant(NativeVariant variant) {
  return Variant(
    kind: VariantKind.values[variant.kind],
    text: variant.text.toDartString(),
    ipa: variant.ipa.toDartString(),
    label: variant.label.toDartString(),
    audio: _readAudio(variant.audioId, variant.audioName),
  );
}

Entry _readEntry(NativeEntry entry) {
  return Entry(
    id: entry.id,
    lemma: entry.lemma.toDartString(),
    ipa: entry.ipa.toDartString(),
    partOfSpeech: entry.partOfSpeech.toDartString(),
    grammar: entry.grammar.toDartString(),
    audio: _readAudio(entry.audioId, entry.audioName),
    variants: List<Variant>.generate(
      entry.variantCount,
      (int index) => _readVariant((entry.variants + index).ref),
    ),
    glosses: List<String>.generate(
      entry.glossCount,
      (int index) => (entry.glosses + index).value.toDartString(),
    ),
  );
}

Pointer<NativeEntry> _writeEntry(Entry entry, Arena arena) {
  Pointer<Utf8> text(String value) => value.toNativeUtf8(allocator: arena);

  final Pointer<NativeVariant> variants = arena<NativeVariant>(
    entry.variants.length,
  );
  for (int i = 0; i < entry.variants.length; i++) {
    final Variant source = entry.variants[i];
    (variants + i).ref
      ..kind = source.kind.index
      ..text = text(source.text)
      ..ipa = text(source.ipa)
      ..label = text(source.label)
      ..audioId = source.audio?.id ?? 0
      ..audioName = nullptr;
  }
  final Pointer<Pointer<Utf8>> glosses = arena<Pointer<Utf8>>(
    entry.glosses.length,
  );
  for (int i = 0; i < entry.glosses.length; i++) {
    (glosses + i).value = text(entry.glosses[i]);
  }
  final Pointer<NativeEntry> native = arena<NativeEntry>();
  native.ref
    ..id = entry.id
    ..lemma = text(entry.lemma)
    ..ipa = text(entry.ipa)
    ..partOfSpeech = text(entry.partOfSpeech)
    ..grammar = text(entry.grammar)
    ..audioId = entry.audio?.id ?? 0
    ..audioName = nullptr
    ..variants = variants
    ..variantCount = entry.variants.length
    ..glosses = glosses
    ..glossCount = entry.glosses.length;
  return native;
}
