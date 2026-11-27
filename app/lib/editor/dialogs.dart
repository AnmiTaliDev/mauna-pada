import 'package:flutter/material.dart';
import 'package:mauna/mauna.dart';

const double _alertWidth = 420;

Future<T?> _showAlert<T>({
  required BuildContext context,
  required String title,
  required String message,
  required List<Widget> Function(BuildContext context) actions,
}) {
  return showMaunaDialog<T>(
    context: context,
    builder: (BuildContext context) {
      final MaunaThemeData theme = MaunaThemeData.of(context);
      return ConstrainedBox(
        constraints: const BoxConstraints(maxWidth: _alertWidth),
        child: Material(
          type: MaterialType.transparency,
          child: MaunaDialog(
            title: title,
            child: Padding(
              padding: EdgeInsets.all(theme.spacing.lg),
              child: Column(
                mainAxisSize: MainAxisSize.min,
                crossAxisAlignment: CrossAxisAlignment.stretch,
                children: <Widget>[
                  Text(message, style: theme.uiStyle),
                  SizedBox(height: theme.spacing.lg),
                  Wrap(
                    alignment: WrapAlignment.end,
                    spacing: theme.spacing.sm,
                    runSpacing: theme.spacing.sm,
                    children: actions(context),
                  ),
                ],
              ),
            ),
          ),
        ),
      );
    },
  );
}

Future<void> showError(BuildContext context, String message) {
  return _showAlert<void>(
    context: context,
    title: 'Error',
    message: message,
    actions: (BuildContext context) => <Widget>[
      MaunaButton(
        label: 'OK',
        prominent: true,
        onPressed: () => Navigator.of(context).pop(),
      ),
    ],
  );
}

Future<bool> confirmDelete(BuildContext context, String lemma) async {
  final bool? confirmed = await _showAlert<bool>(
    context: context,
    title: 'Delete entry',
    message: 'Delete "$lemma"? This cannot be undone.',
    actions: (BuildContext context) => <Widget>[
      MaunaButton(
        label: 'Cancel',
        onPressed: () => Navigator.of(context).pop(false),
      ),
      MaunaButton(
        label: 'Delete',
        prominent: true,
        onPressed: () => Navigator.of(context).pop(true),
      ),
    ],
  );
  return confirmed ?? false;
}

enum UnsavedChoice { cancel, discard, save }

Future<UnsavedChoice> askUnsaved(BuildContext context) async {
  final UnsavedChoice? choice = await _showAlert<UnsavedChoice>(
    context: context,
    title: 'Unsaved changes',
    message: 'Save the changes to this entry?',
    actions: (BuildContext context) => <Widget>[
      for (final (UnsavedChoice value, String label)
          in const <(UnsavedChoice, String)>[
            (UnsavedChoice.cancel, 'Cancel'),
            (UnsavedChoice.discard, 'Discard'),
            (UnsavedChoice.save, 'Save changes'),
          ])
        MaunaButton(
          label: label,
          prominent: value == UnsavedChoice.save,
          onPressed: () => Navigator.of(context).pop(value),
        ),
    ],
  );
  return choice ?? UnsavedChoice.cancel;
}
