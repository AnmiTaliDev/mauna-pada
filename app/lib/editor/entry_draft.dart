import '../engine/models.dart';
import 'text_input.dart';

class VariantDraft {
  VariantDraft([Variant variant = const Variant()])
    : kind = variant.kind,
      text = TextInput(variant.text),
      ipa = TextInput(variant.ipa),
      label = TextInput(variant.label),
      audio = variant.audio;

  VariantKind kind;

  final TextInput text;

  final TextInput ipa;

  final TextInput label;

  AudioClip? audio;

  Variant get value {
    final bool spoken = kind == VariantKind.pronunciation;
    return Variant(
      kind: kind,
      text: text.text,
      ipa: spoken ? ipa.text : '',
      label: label.text,
      audio: spoken ? audio : null,
    );
  }

  void dispose() {
    text.dispose();
    ipa.dispose();
    label.dispose();
  }
}

class EntryDraft {
  EntryDraft(this.saved)
    : lemma = TextInput(saved.lemma),
      ipa = TextInput(saved.ipa),
      partOfSpeech = TextInput(saved.partOfSpeech),
      grammar = TextInput(saved.grammar),
      audio = saved.audio,
      variants = saved.variants.map(VariantDraft.new).toList(),
      glosses = saved.glosses.map(TextInput.new).toList();

  final Entry saved;

  final TextInput lemma;

  final TextInput ipa;

  final TextInput partOfSpeech;

  final TextInput grammar;

  AudioClip? audio;

  final List<VariantDraft> variants;

  final List<TextInput> glosses;

  final List<void Function()> _removed = <void Function()>[];

  Entry get value => Entry(
    id: saved.id,
    lemma: lemma.text,
    ipa: ipa.text,
    partOfSpeech: partOfSpeech.text,
    grammar: grammar.text,
    audio: audio,
    variants: variants.map((VariantDraft draft) => draft.value).toList(),
    glosses: glosses.map((TextInput input) => input.text).toList(),
  );

  bool get isDirty => value != saved;

  void removeVariant(VariantDraft variant) {
    variants.remove(variant);
    _removed.add(variant.dispose);
  }

  void removeGloss(TextInput gloss) {
    glosses.remove(gloss);
    _removed.add(gloss.dispose);
  }

  void dispose() {
    for (final TextInput input in <TextInput>[
      lemma,
      ipa,
      partOfSpeech,
      grammar,
      ...glosses,
    ]) {
      input.dispose();
    }
    for (final VariantDraft variant in variants) {
      variant.dispose();
    }
    for (final void Function() dispose in _removed) {
      dispose();
    }
  }
}
