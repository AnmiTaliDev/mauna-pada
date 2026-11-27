import 'package:flutter/foundation.dart';

enum VariantKind { spelling, pronunciation }

enum MatchKind { all, exact, normalized, prefix, substring, fuzzy }

@immutable
class AudioClip {
  const AudioClip({required this.id, required this.name});

  final int id;

  final String name;

  @override
  bool operator ==(Object other) =>
      other is AudioClip && other.id == id && other.name == name;

  @override
  int get hashCode => Object.hash(id, name);
}

@immutable
class Variant {
  const Variant({
    this.kind = VariantKind.spelling,
    this.text = '',
    this.ipa = '',
    this.label = '',
    this.audio,
  });

  final VariantKind kind;

  final String text;

  final String ipa;

  final String label;

  final AudioClip? audio;

  @override
  bool operator ==(Object other) =>
      other is Variant &&
      other.kind == kind &&
      other.text == text &&
      other.ipa == ipa &&
      other.label == label &&
      other.audio == audio;

  @override
  int get hashCode => Object.hash(kind, text, ipa, label, audio);
}

@immutable
class Entry {
  const Entry({
    this.id = 0,
    this.lemma = '',
    this.ipa = '',
    this.partOfSpeech = '',
    this.grammar = '',
    this.audio,
    this.variants = const <Variant>[],
    this.glosses = const <String>[],
  });

  final int id;

  final String lemma;

  final String ipa;

  final String partOfSpeech;

  final String grammar;

  final AudioClip? audio;

  final List<Variant> variants;

  final List<String> glosses;

  @override
  bool operator ==(Object other) =>
      other is Entry &&
      other.id == id &&
      other.lemma == lemma &&
      other.ipa == ipa &&
      other.partOfSpeech == partOfSpeech &&
      other.grammar == grammar &&
      other.audio == audio &&
      listEquals(other.variants, variants) &&
      listEquals(other.glosses, glosses);

  @override
  int get hashCode => Object.hash(
    id,
    lemma,
    ipa,
    partOfSpeech,
    grammar,
    audio,
    Object.hashAll(variants),
    Object.hashAll(glosses),
  );
}

class SearchHit {
  const SearchHit({
    required this.entryId,
    required this.lemma,
    required this.matched,
    required this.match,
    required this.distance,
  });

  final int entryId;

  final String lemma;

  final String matched;

  final MatchKind match;

  final int distance;
}
