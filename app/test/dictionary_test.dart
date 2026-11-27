import 'dart:io';

import 'package:flutter_test/flutter_test.dart';
import 'package:mauna_pada/engine/bindings.dart';
import 'package:mauna_pada/engine/dictionary.dart';
import 'package:mauna_pada/engine/models.dart';

import 'engine.dart';

void main() {
  final PadaBindings bindings = loadEngine();
  late Directory directory;
  late Dictionary dictionary;

  setUp(() {
    directory = Directory.systemTemp.createTempSync('pada словарь ');
    dictionary = Dictionary.open(
      bindings,
      '${directory.path}/ŋ.pada',
      create: true,
    );
  });

  tearDown(() {
    dictionary.close();
    directory.deleteSync(recursive: true);
  });

  File wave(String name) {
    final List<int> bytes = <int>[
      ...'RIFF'.codeUnits,
      52,
      0,
      0,
      0,
      ...'WAVEfmt '.codeUnits,
      16,
      0,
      0,
      0,
      1,
      0,
      1,
      0,
      0x40,
      0x1f,
      0,
      0,
      0x80,
      0x3e,
      0,
      0,
      2,
      0,
      16,
      0,
      ...'data'.codeUnits,
      16,
      0,
      0,
      0,
      ...List<int>.filled(16, 0),
    ];
    return File('${directory.path}/$name')..writeAsBytesSync(bytes);
  }

  test('an entry survives a round trip through the engine', () {
    final AudioClip clip = dictionary.importAudio(wave('звук 𐍈.wav').path);
    final Entry entry = Entry(
      lemma: 'ŋáma',
      ipa: 'ˈŋá.ma',
      partOfSpeech: 'сущ.',
      grammar: 'class 3, pl. maŋáma',
      audio: clip,
      variants: <Variant>[
        const Variant(text: 'ngama', label: 'old'),
        Variant(
          kind: VariantKind.pronunciation,
          ipa: 'ˈna.ma',
          label: 'north',
          audio: clip,
        ),
      ],
      glosses: const <String>['water', 'вода 💧'],
    );

    final int id = dictionary.save(entry);

    expect(
      dictionary.load(id),
      Entry(
        id: id,
        lemma: entry.lemma,
        ipa: entry.ipa,
        partOfSpeech: entry.partOfSpeech,
        grammar: entry.grammar,
        audio: entry.audio,
        variants: entry.variants,
        glosses: entry.glosses,
      ),
    );
  });

  test('search ignores diacritics and tolerates a typo', () {
    final int id = dictionary.save(const Entry(lemma: 'ŋáma'));

    final SearchHit plain = dictionary.search('NGAMA').single;
    expect(plain.entryId, id);
    expect(plain.match, MatchKind.normalized);
    final SearchHit typo = dictionary.search('ngamo').single;
    expect(typo.match, MatchKind.fuzzy);
    expect(typo.distance, 1);
    expect(dictionary.search('xyz'), isEmpty);
  });

  test('errors carry the engine message', () {
    expect(() => dictionary.save(const Entry()), throwsA(isA<PadaException>()));
    expect(
      () => dictionary.importAudio('${directory.path}/missing.wav'),
      throwsA(
        isA<PadaException>().having(
          (PadaException error) => error.message,
          'message',
          'the file cannot be read or opened',
        ),
      ),
    );
  });

  test('a closed dictionary refuses calls', () {
    dictionary.close();
    expect(() => dictionary.search(''), throwsA(isA<PadaException>()));
  });
}
