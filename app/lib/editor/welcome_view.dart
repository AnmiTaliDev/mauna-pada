import 'package:flutter/widgets.dart';
import 'package:mauna/mauna.dart';

class WelcomeView extends StatelessWidget {
  const WelcomeView({
    super.key,
    required this.onNewDictionary,
    required this.onOpenDictionary,
  });

  final VoidCallback onNewDictionary;

  final VoidCallback onOpenDictionary;

  @override
  Widget build(BuildContext context) {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    return Center(
      child: Column(
        mainAxisSize: MainAxisSize.min,
        spacing: theme.spacing.xl,
        children: <Widget>[
          Text(
            'Get started with Mauna Pada',
            textAlign: TextAlign.center,
            style: theme.uiStyle.copyWith(
              fontSize: theme.typeScale.title,
              fontWeight: FontWeight.w600,
            ),
          ),
          Wrap(
            alignment: WrapAlignment.center,
            spacing: theme.spacing.sm,
            runSpacing: theme.spacing.sm,
            children: <Widget>[
              MaunaButton(
                label: 'New dictionary',
                prominent: true,
                onPressed: onNewDictionary,
              ),
              MaunaButton(
                label: 'Open dictionary',
                onPressed: onOpenDictionary,
              ),
            ],
          ),
        ],
      ),
    );
  }
}
