import 'package:flutter/widgets.dart';
import 'package:mauna/mauna.dart';

class TextInput {
  TextInput([String text = ''])
    : controller = TextEditingController(text: text);

  final TextEditingController controller;

  final FocusNode focusNode = FocusNode();

  String get text => controller.text;

  void dispose() {
    controller.dispose();
    focusNode.dispose();
  }
}

class LabeledField extends StatelessWidget {
  const LabeledField({
    super.key,
    required this.label,
    required this.input,
    this.onChanged,
    this.autofocus = false,
  });

  static const double labelWidth = 130;

  final String label;

  final TextInput input;

  final ValueChanged<String>? onChanged;

  final bool autofocus;

  @override
  Widget build(BuildContext context) {
    return FieldRow(
      label: label,
      child: MaunaTextField(
        key: ValueKey<String>('field-$label'),
        controller: input.controller,
        focusNode: input.focusNode,
        placeholder: label,
        onChanged: onChanged,
        autofocus: autofocus,
      ),
    );
  }
}

class FieldRow extends StatelessWidget {
  const FieldRow({super.key, required this.label, required this.child});

  final String label;

  final Widget child;

  @override
  Widget build(BuildContext context) {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    return Padding(
      padding: EdgeInsets.symmetric(
        horizontal: theme.spacing.md,
        vertical: theme.spacing.xs,
      ),
      child: Row(
        spacing: theme.spacing.md,
        children: <Widget>[
          SizedBox(
            width: LabeledField.labelWidth,
            child: Text(label, style: theme.uiStyle),
          ),
          Expanded(child: child),
        ],
      ),
    );
  }
}
