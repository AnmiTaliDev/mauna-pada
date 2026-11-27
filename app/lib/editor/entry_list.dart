import 'package:flutter/widgets.dart';
import 'package:mauna/mauna.dart';

import '../engine/models.dart';

class EntryList extends StatefulWidget {
  const EntryList({
    super.key,
    required this.hits,
    required this.selectedId,
    required this.onSelected,
  });

  final List<SearchHit> hits;

  final int? selectedId;

  final ValueChanged<int> onSelected;

  @override
  State<EntryList> createState() => _EntryListState();
}

class _EntryListState extends State<EntryList> {
  static const double rowExtent = 44;

  final ScrollController _scroll = ScrollController();

  @override
  void didUpdateWidget(EntryList oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (oldWidget.selectedId != widget.selectedId) {
      WidgetsBinding.instance.addPostFrameCallback(_revealSelected);
    }
  }

  @override
  void dispose() {
    _scroll.dispose();
    super.dispose();
  }

  void _revealSelected(Duration _) {
    if (!mounted || !_scroll.hasClients) {
      return;
    }
    final int index = widget.hits.indexWhere(
      (SearchHit hit) => hit.entryId == widget.selectedId,
    );
    if (index < 0) {
      return;
    }
    final double top = index * rowExtent;
    final double bottom = top + rowExtent;
    final ScrollPosition position = _scroll.position;
    if (top < position.pixels) {
      _scroll.jumpTo(top);
    } else if (bottom > position.pixels + position.viewportDimension) {
      _scroll.jumpTo(bottom - position.viewportDimension);
    }
  }

  Widget _row(BuildContext context, SearchHit hit) {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    final bool selected = hit.entryId == widget.selectedId;
    return Semantics(
      button: true,
      selected: selected,
      child: MaunaPressable(
        onPressed: () => widget.onSelected(hit.entryId),
        builder: (BuildContext context, bool hovered, bool focused) {
          return MaunaFocusRing(
            visible: focused,
            radius: theme.radiusSm,
            child: Container(
              padding: EdgeInsets.symmetric(horizontal: theme.spacing.sm),
              decoration: BoxDecoration(
                color: selected || hovered ? theme.fill : null,
                borderRadius: BorderRadius.circular(theme.radiusSm),
              ),
              child: Column(
                mainAxisAlignment: MainAxisAlignment.center,
                crossAxisAlignment: CrossAxisAlignment.stretch,
                children: <Widget>[
                  Text(
                    hit.lemma,
                    maxLines: 1,
                    overflow: TextOverflow.ellipsis,
                    style: theme.uiStyle.copyWith(
                      fontWeight: selected ? FontWeight.w500 : FontWeight.w400,
                    ),
                  ),
                  if (hit.matched != hit.lemma)
                    Text(
                      hit.matched,
                      maxLines: 1,
                      overflow: TextOverflow.ellipsis,
                      style: theme.captionStyle,
                    ),
                ],
              ),
            ),
          );
        },
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    return ListView.builder(
      controller: _scroll,
      padding: EdgeInsets.symmetric(horizontal: theme.spacing.sm),
      itemExtent: rowExtent,
      itemCount: widget.hits.length,
      itemBuilder: (BuildContext context, int index) =>
          _row(context, widget.hits[index]),
    );
  }
}
