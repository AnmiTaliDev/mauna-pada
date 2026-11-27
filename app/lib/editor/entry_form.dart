import 'package:flutter/widgets.dart';
import 'package:mauna/mauna.dart';

import '../engine/models.dart';
import 'audio_row.dart';
import 'entry_draft.dart';
import 'text_input.dart';

const double _formWidth = 720;
const double _kindWidth = 240;

class EntryForm extends StatefulWidget {
  const EntryForm({
    super.key,
    required this.draft,
    required this.onChanged,
    required this.onPickAudio,
    required this.onPlay,
    required this.onDelete,
  });

  final EntryDraft draft;

  final VoidCallback onChanged;

  final Future<AudioClip?> Function() onPickAudio;

  final ValueChanged<AudioClip> onPlay;

  final VoidCallback? onDelete;

  @override
  State<EntryForm> createState() => _EntryFormState();
}

class _EntryFormState extends State<EntryForm> {
  EntryDraft get _draft => widget.draft;

  void _change(VoidCallback change) {
    setState(change);
    widget.onChanged();
  }

  Future<void> _attach(ValueChanged<AudioClip> assign) async {
    final AudioClip? clip = await widget.onPickAudio();
    if (clip != null && mounted) {
      _change(() => assign(clip));
    }
  }

  Widget _field(String label, TextInput input, {bool autofocus = false}) {
    return LabeledField(
      label: label,
      input: input,
      autofocus: autofocus,
      onChanged: (String _) => widget.onChanged(),
    );
  }

  Widget _padded(Widget child) {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    return Padding(
      padding: EdgeInsets.symmetric(vertical: theme.spacing.xs),
      child: child,
    );
  }

  Widget _buttonRow(String label, VoidCallback onPressed) {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    return Padding(
      padding: EdgeInsets.symmetric(
        horizontal: theme.spacing.md,
        vertical: theme.spacing.sm,
      ),
      child: Align(
        alignment: Alignment.centerLeft,
        child: MaunaButton(label: label, onPressed: onPressed),
      ),
    );
  }

  Widget _headword() {
    return MaunaFormSection(
      title: 'Headword',
      children: <Widget>[
        _padded(_field('Lemma', _draft.lemma, autofocus: _draft.saved.id == 0)),
        _padded(_field('IPA', _draft.ipa)),
        _padded(
          AudioRow(
            clip: _draft.audio,
            onAttach: () => _attach((AudioClip clip) => _draft.audio = clip),
            onPlay: widget.onPlay,
            onRemove: () => _change(() => _draft.audio = null),
          ),
        ),
      ],
    );
  }

  Widget _grammar() {
    return MaunaFormSection(
      title: 'Grammar',
      children: <Widget>[
        _padded(_field('Part of speech', _draft.partOfSpeech)),
        _padded(_field('Grammar note', _draft.grammar)),
      ],
    );
  }

  Widget _variant(VariantDraft variant) {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    return Padding(
      key: ObjectKey(variant),
      padding: EdgeInsets.symmetric(vertical: theme.spacing.sm),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: <Widget>[
          Padding(
            padding: EdgeInsets.symmetric(
              horizontal: theme.spacing.md,
              vertical: theme.spacing.xs,
            ),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: <Widget>[
                SizedBox(
                  width: _kindWidth,
                  child: MaunaSegmentedControl<VariantKind>(
                    segments: const <VariantKind, String>{
                      VariantKind.spelling: 'Spelling',
                      VariantKind.pronunciation: 'Pronunciation',
                    },
                    selected: variant.kind,
                    onChanged: (VariantKind kind) =>
                        _change(() => variant.kind = kind),
                  ),
                ),
                MaunaButton(
                  label: 'Remove variant',
                  onPressed: () => _change(() => _draft.removeVariant(variant)),
                ),
              ],
            ),
          ),
          _field('Form', variant.text),
          if (variant.kind == VariantKind.pronunciation) ...<Widget>[
            _field('Variant IPA', variant.ipa),
            AudioRow(
              clip: variant.audio,
              onAttach: () => _attach((AudioClip clip) => variant.audio = clip),
              onPlay: widget.onPlay,
              onRemove: () => _change(() => variant.audio = null),
            ),
          ],
          _field('Usage label', variant.label),
        ],
      ),
    );
  }

  Widget _variants() {
    return MaunaFormSection(
      title: 'Variants',
      children: <Widget>[
        ..._draft.variants.map(_variant),
        _buttonRow(
          'Add variant',
          () => _change(() => _draft.variants.add(VariantDraft())),
        ),
      ],
    );
  }

  Widget _gloss(int index) {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    final TextInput gloss = _draft.glosses[index];
    return Row(
      key: ObjectKey(gloss),
      children: <Widget>[
        Expanded(child: _padded(_field('Meaning ${index + 1}', gloss))),
        Padding(
          padding: EdgeInsets.only(right: theme.spacing.md),
          child: MaunaButton(
            label: 'Remove',
            onPressed: () => _change(() => _draft.removeGloss(gloss)),
          ),
        ),
      ],
    );
  }

  Widget _meanings() {
    return MaunaFormSection(
      title: 'Meanings',
      children: <Widget>[
        for (int i = 0; i < _draft.glosses.length; i++) _gloss(i),
        _buttonRow(
          'Add meaning',
          () => _change(() => _draft.glosses.add(TextInput())),
        ),
      ],
    );
  }

  @override
  Widget build(BuildContext context) {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    final VoidCallback? onDelete = widget.onDelete;
    return SingleChildScrollView(
      padding: EdgeInsets.all(theme.spacing.xl),
      child: Center(
        child: ConstrainedBox(
          constraints: const BoxConstraints(maxWidth: _formWidth),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.stretch,
            spacing: theme.spacing.xl,
            children: <Widget>[
              _headword(),
              _grammar(),
              _variants(),
              _meanings(),
              if (onDelete != null)
                Align(
                  alignment: Alignment.centerRight,
                  child: MaunaButton(
                    label: 'Delete entry',
                    onPressed: onDelete,
                  ),
                ),
            ],
          ),
        ),
      ),
    );
  }
}
