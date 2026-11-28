import 'dart:ui';

import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:mauna/mauna.dart';

import '../engine/bindings.dart';
import '../engine/dictionary.dart';
import '../engine/models.dart';
import '../window/title_bar.dart';
import '../window/window_controls.dart';
import 'dialogs.dart';
import 'entry_draft.dart';
import 'entry_form.dart';
import 'entry_list.dart';
import 'file_picker.dart';
import 'toolbar_menu.dart';
import 'welcome_view.dart';

const double _listWidth = 260;

class MainScreen extends StatefulWidget {
  const MainScreen({
    super.key,
    required this.bindings,
    this.initialPath,
    this.picker = const FilePicker(),
  });

  final PadaBindings bindings;

  final String? initialPath;

  final FilePicker picker;

  @override
  State<MainScreen> createState() => _MainScreenState();
}

class _MainScreenState extends State<MainScreen> {
  final TextEditingController _query = TextEditingController();
  final FocusNode _queryFocus = FocusNode();
  final FocusNode _screenFocus = FocusNode();
  late final AppLifecycleListener _lifecycle;

  Dictionary? _dictionary;
  List<SearchHit> _hits = const <SearchHit>[];
  EntryDraft? _draft;
  bool _busy = false;

  bool get _dirty => _draft?.isDirty ?? false;

  @override
  void initState() {
    super.initState();
    _lifecycle = AppLifecycleListener(onExitRequested: _requestExit);
    final String? path = widget.initialPath;
    if (path != null) {
      WidgetsBinding.instance.addPostFrameCallback(
        (Duration _) => _guard(() => _show(path, create: false)),
      );
    }
  }

  @override
  void dispose() {
    _lifecycle.dispose();
    _draft?.dispose();
    _dictionary?.close();
    _query.dispose();
    _queryFocus.dispose();
    _screenFocus.dispose();
    super.dispose();
  }

  Future<void> _guard(Future<void> Function() action) async {
    if (_busy) {
      return;
    }
    _busy = true;
    try {
      await action();
    } on PadaException catch (error) {
      if (mounted) {
        await showError(context, error.message);
      }
    } finally {
      _busy = false;
    }
  }

  Future<bool> _release() async {
    if (!_dirty) {
      return true;
    }
    switch (await askUnsaved(context)) {
      case UnsavedChoice.cancel:
        return false;
      case UnsavedChoice.discard:
        return true;
      case UnsavedChoice.save:
        _save();
        return true;
    }
  }

  Future<AppExitResponse> _requestExit() async {
    AppExitResponse response = AppExitResponse.cancel;
    await _guard(() async {
      if (await _release()) {
        _dictionary?.close();
        _dictionary = null;
        response = AppExitResponse.exit;
      }
    });
    return response;
  }

  void _setDraft(EntryDraft? draft) {
    final EntryDraft? previous = _draft;
    setState(() => _draft = draft);
    if (previous != null) {
      WidgetsBinding.instance.addPostFrameCallback(
        (Duration _) => previous.dispose(),
      );
    }
  }

  void _refresh() {
    setState(() {
      _hits = _dictionary?.search(_query.text) ?? const <SearchHit>[];
    });
  }

  Future<void> _show(String path, {required bool create}) async {
    final Dictionary next = Dictionary.open(
      widget.bindings,
      path,
      create: create,
    );
    _dictionary?.close();
    _dictionary = next;
    _query.clear();
    _setDraft(null);
    _refresh();
  }

  Future<void> _chooseDictionary({required bool create}) {
    return _guard(() async {
      if (!await _release()) {
        return;
      }
      final String? path = create
          ? await widget.picker.newDictionary()
          : await widget.picker.existingDictionary();
      if (path != null && mounted) {
        await _show(path, create: create);
      }
    });
  }

  Future<void> _select(int id) {
    return _guard(() async {
      final Dictionary? dictionary = _dictionary;
      if (dictionary == null || _draft?.saved.id == id) {
        return;
      }
      if (await _release()) {
        _setDraft(EntryDraft(dictionary.load(id)));
      }
    });
  }

  Future<void> _newEntry() {
    return _guard(() async {
      if (_dictionary != null && await _release()) {
        _setDraft(EntryDraft(const Entry()));
      }
    });
  }

  void _save() {
    final Dictionary? dictionary = _dictionary;
    final EntryDraft? draft = _draft;
    if (dictionary == null || draft == null) {
      return;
    }
    if (draft.lemma.text.trim().isEmpty) {
      throw const PadaException('The lemma is empty.');
    }
    if (draft.variants.any(_isIncomplete)) {
      throw const PadaException(
        'A spelling variant needs a form. A pronunciation variant needs a form or IPA.',
      );
    }
    final int id = dictionary.save(draft.value);
    _setDraft(EntryDraft(dictionary.load(id)));
    _refresh();
  }

  bool _isIncomplete(VariantDraft variant) {
    final Variant value = variant.value;
    return value.text.trim().isEmpty && value.ipa.trim().isEmpty;
  }

  Future<void> _saveRequested() {
    return _guard(() async {
      if (_dirty) {
        _save();
      }
    });
  }

  Future<void> _delete() {
    return _guard(() async {
      final Dictionary? dictionary = _dictionary;
      final Entry? entry = _draft?.saved;
      if (dictionary == null || entry == null || entry.id == 0) {
        return;
      }
      if (await confirmDelete(context, entry.lemma)) {
        dictionary.delete(entry.id);
        _setDraft(null);
        _refresh();
      }
    });
  }

  Future<AudioClip?> _pickAudio() async {
    AudioClip? clip;
    await _guard(() async {
      final String? path = await widget.picker.audio();
      if (path != null) {
        clip = _dictionary?.importAudio(path);
      }
    });
    return clip;
  }

  Future<void> _play(AudioClip clip) {
    return _guard(() async => _dictionary?.play(clip));
  }

  void _step(int offset) {
    if (_hits.isEmpty) {
      return;
    }
    final int current = _hits.indexWhere(
      (SearchHit hit) => hit.entryId == _draft?.saved.id,
    );
    final int next = current < 0
        ? 0
        : (current + offset).clamp(0, _hits.length - 1);
    _select(_hits[next].entryId);
  }

  void _focusSearch() {
    _queryFocus.requestFocus();
    _query.selection = TextSelection(
      baseOffset: 0,
      extentOffset: _query.text.length,
    );
  }

  Map<ShortcutActivator, VoidCallback>
  get _shortcuts => <ShortcutActivator, VoidCallback>{
    const SingleActivator(LogicalKeyboardKey.keyS, control: true):
        _saveRequested,
    const SingleActivator(LogicalKeyboardKey.keyN, control: true): _newEntry,
    const SingleActivator(
      LogicalKeyboardKey.keyN,
      control: true,
      shift: true,
    ): () =>
        _chooseDictionary(create: true),
    const SingleActivator(LogicalKeyboardKey.keyO, control: true): () =>
        _chooseDictionary(create: false),
    const SingleActivator(LogicalKeyboardKey.keyF, control: true): _focusSearch,
  };

  List<MenuEntry> get _fileEntries => <MenuEntry>[
    MenuEntry(
      'New dictionary',
      () => _chooseDictionary(create: true),
      shortcut: 'Ctrl+Shift+N',
    ),
    MenuEntry(
      'Open dictionary',
      () => _chooseDictionary(create: false),
      shortcut: 'Ctrl+O',
    ),
    if (_dictionary != null) ...<MenuEntry>[
      const MenuEntry.separator(),
      MenuEntry('New entry', _newEntry, shortcut: 'Ctrl+N'),
      if (_dirty) MenuEntry('Save entry', _saveRequested, shortcut: 'Ctrl+S'),
    ],
  ];

  String get _windowTitle {
    final Dictionary? dictionary = _dictionary;
    if (dictionary == null) {
      return 'Mauna Pada';
    }
    final String name = dictionary.path.split('/').last;
    return _dirty ? '$name •' : name;
  }

  Widget _toolbar() {
    return MaunaToolbar(
      leading: <Widget>[ToolbarMenu(label: 'File', entries: _fileEntries)],
      center: WindowTitle(title: _windowTitle),
      trailing: <Widget>[if (WindowControls.available) ...windowButtons()],
    );
  }

  Widget _searchPane() {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    return Container(
      width: _listWidth,
      decoration: BoxDecoration(
        color: theme.bgChrome,
        border: Border(
          right: BorderSide(
            color: theme.line,
            width: theme.metrics.borderWidth,
          ),
        ),
      ),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        spacing: theme.spacing.xs,
        children: <Widget>[
          Padding(
            padding: EdgeInsets.all(theme.spacing.sm),
            child: Row(
              spacing: theme.spacing.sm,
              children: <Widget>[
                Expanded(
                  child: CallbackShortcuts(
                    bindings: <ShortcutActivator, VoidCallback>{
                      const SingleActivator(LogicalKeyboardKey.arrowDown): () =>
                          _step(1),
                      const SingleActivator(LogicalKeyboardKey.arrowUp): () =>
                          _step(-1),
                    },
                    child: MaunaTextField(
                      key: const ValueKey<String>('search'),
                      controller: _query,
                      focusNode: _queryFocus,
                      placeholder: 'Search',
                      onChanged: (String _) => _refresh(),
                      onSubmitted: (String _) {
                        if (_hits.isNotEmpty) {
                          _select(_hits.first.entryId);
                        }
                      },
                    ),
                  ),
                ),
                MaunaButton(label: 'New entry', onPressed: _newEntry),
              ],
            ),
          ),
          Expanded(
            child: EntryList(
              hits: _hits,
              selectedId: _draft?.saved.id,
              onSelected: _select,
            ),
          ),
        ],
      ),
    );
  }

  Widget _content() {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    final EntryDraft? draft = _draft;
    if (_dictionary == null) {
      return WelcomeView(
        onNewDictionary: () => _chooseDictionary(create: true),
        onOpenDictionary: () => _chooseDictionary(create: false),
      );
    }
    if (draft == null) {
      return Center(
        child: Text(
          'Select an entry or create a new one.',
          style: theme.captionStyle,
        ),
      );
    }
    return EntryForm(
      key: ObjectKey(draft),
      draft: draft,
      onChanged: () => setState(() {}),
      onPickAudio: _pickAudio,
      onPlay: _play,
      onDelete: draft.saved.id == 0 ? null : _delete,
    );
  }

  String get _countLabel {
    final int count = _hits.length;
    final String noun = _query.text.trim().isEmpty ? 'entry' : 'match';
    if (count == 1) {
      return '1 $noun';
    }
    return '$count ${noun == 'entry' ? 'entries' : 'matches'}';
  }

  @override
  Widget build(BuildContext context) {
    final MaunaThemeData theme = MaunaThemeData.of(context);
    return CallbackShortcuts(
      bindings: _shortcuts,
      child: Focus(
        focusNode: _screenFocus,
        autofocus: true,
        child: Stack(
          children: <Widget>[
            _body(theme),
            if (WindowControls.available) const ResizeHandles(),
          ],
        ),
      ),
    );
  }

  Widget _body(MaunaThemeData theme) {
    return ColoredBox(
      color: theme.bgCanvas,
      child: Column(
        children: <Widget>[
          _toolbar(),
          Expanded(
            child: Row(
              crossAxisAlignment: CrossAxisAlignment.stretch,
              children: <Widget>[
                if (_dictionary != null) _searchPane(),
                Expanded(child: _content()),
              ],
            ),
          ),
          MaunaStatusBar(
            leading: <String>[if (_dictionary != null) _countLabel],
          ),
        ],
      ),
    );
  }
}
