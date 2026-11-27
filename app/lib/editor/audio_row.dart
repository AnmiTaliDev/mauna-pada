import 'package:flutter/widgets.dart';
import 'package:mauna/mauna.dart';

import '../engine/models.dart';
import 'text_input.dart';

class AudioRow extends StatelessWidget {
  const AudioRow({
    super.key,
    required this.clip,
    required this.onAttach,
    required this.onPlay,
    required this.onRemove,
  });

  final AudioClip? clip;

  final VoidCallback onAttach;

  final ValueChanged<AudioClip> onPlay;

  final VoidCallback onRemove;

  @override
  Widget build(BuildContext context) {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    final AudioClip? current = clip;
    return FieldRow(
      label: 'Audio',
      child: Row(
        spacing: theme.spacing.sm,
        children: <Widget>[
          Expanded(
            child: Text(
              current?.name ?? 'No file',
              maxLines: 1,
              overflow: TextOverflow.ellipsis,
              style: current == null ? theme.captionStyle : theme.uiStyle,
            ),
          ),
          if (current != null) ...<Widget>[
            MaunaButton(label: 'Play', onPressed: () => onPlay(current)),
            MaunaButton(label: 'Remove audio', onPressed: onRemove),
          ],
          MaunaButton(
            label: current == null ? 'Attach audio' : 'Replace audio',
            onPressed: onAttach,
          ),
        ],
      ),
    );
  }
}
