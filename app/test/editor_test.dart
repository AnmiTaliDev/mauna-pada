import 'dart:io';
import 'dart:ui';

import 'package:flutter/services.dart';
import 'package:flutter/widgets.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:mauna_pada/app.dart';
import 'package:mauna_pada/editor/file_picker.dart';
import 'package:mauna_pada/engine/bindings.dart';
import 'package:mauna_pada/engine/dictionary.dart';
import 'package:mauna_pada/engine/models.dart';

import 'engine.dart';

class FixedPicker extends FilePicker {
  const FixedPicker(this.path);

  final String path;

  @override
  Future<String?> newDictionary() async => path;
}

Finder field(String label) => find.byKey(ValueKey<String>('field-$label'));

final Finder searchField = find.byKey(const ValueKey<String>('search'));

Future<void> enter(WidgetTester tester, Finder target, String text) async {
  await tester.ensureVisible(target);
  await tester.tap(target);
  await tester.pump();
  tester.testTextInput.enterText(text);
  await tester.pump();
}

Future<void> press(WidgetTester tester, String label) async {
  final Finder target = find.text(label);
  await tester.ensureVisible(target);
  await tester.tap(target);
  await tester.pumpAndSettle();
}

Future<void> shortcut(WidgetTester tester, LogicalKeyboardKey key) async {
  await tester.sendKeyDownEvent(LogicalKeyboardKey.controlLeft);
  await tester.sendKeyEvent(key);
  await tester.sendKeyUpEvent(LogicalKeyboardKey.controlLeft);
  await tester.pumpAndSettle();
}

void main() {
  final PadaBindings bindings = loadEngine();
  late Directory directory;
  late String path;

  setUp(() {
    directory = Directory.systemTemp.createTempSync('pada-editor-');
    path = '${directory.path}/test.pada';
  });

  tearDown(() => directory.deleteSync(recursive: true));

  Future<void> start(WidgetTester tester) async {
    tester.view.physicalSize = const Size(1200, 900);
    tester.view.devicePixelRatio = 1;
    addTearDown(tester.view.reset);
    await tester.pumpWidget(
      PadaApp(bindings: bindings, picker: FixedPicker(path)),
    );
    await press(tester, 'New dictionary');
  }

  List<String> recordWindowCalls(WidgetTester tester) {
    const MethodChannel channel = MethodChannel('mauna_pada/window');
    final List<String> calls = <String>[];
    tester.binding.defaultBinaryMessenger.setMockMethodCallHandler(channel, (
      MethodCall call,
    ) async {
      calls.add(call.method);
      return null;
    });
    addTearDown(
      () => tester.binding.defaultBinaryMessenger.setMockMethodCallHandler(
        channel,
        null,
      ),
    );
    return calls;
  }

  List<Entry> stored() {
    final Dictionary dictionary = Dictionary.open(bindings, path);
    final List<Entry> entries = dictionary
        .search('')
        .map((SearchHit hit) => dictionary.load(hit.entryId))
        .toList();
    dictionary.close();
    return entries;
  }

  testWidgets('creates an entry with variants and meanings', (
    WidgetTester tester,
  ) async {
    await start(tester);
    await press(tester, 'New entry');
    await enter(tester, field('Lemma'), 'ŋáma');
    await enter(tester, field('IPA'), 'ˈŋá.ma');
    await press(tester, 'Add variant');
    await enter(tester, field('Form'), 'ngama');
    await press(tester, 'Add meaning');
    await enter(tester, field('Meaning 1'), 'water');
    await shortcut(tester, LogicalKeyboardKey.keyS);

    expect(find.text('1 entry'), findsOneWidget);
    final Entry entry = stored().single;
    expect(entry.lemma, 'ŋáma');
    expect(entry.ipa, 'ˈŋá.ma');
    expect(entry.variants.single.text, 'ngama');
    expect(entry.glosses, <String>['water']);
  });

  testWidgets('searching filters the list', (WidgetTester tester) async {
    await start(tester);
    for (final String lemma in <String>['éclair', 'water']) {
      await shortcut(tester, LogicalKeyboardKey.keyN);
      await enter(tester, field('Lemma'), lemma);
      await shortcut(tester, LogicalKeyboardKey.keyS);
    }
    expect(find.text('2 entries'), findsOneWidget);

    await enter(tester, searchField, 'ecl');

    expect(find.text('1 match'), findsOneWidget);
  });

  testWidgets('leaving a changed entry asks and can be cancelled', (
    WidgetTester tester,
  ) async {
    await start(tester);
    await press(tester, 'New entry');
    await enter(tester, field('Lemma'), 'draft');
    await press(tester, 'New entry');
    expect(find.text('Unsaved changes'), findsOneWidget);
    await press(tester, 'Cancel');
    expect(find.text('draft'), findsOneWidget);

    await press(tester, 'New entry');
    await press(tester, 'Discard');
    expect(find.text('draft'), findsNothing);
    expect(stored(), isEmpty);
  });

  testWidgets('saving from the question keeps the entry', (
    WidgetTester tester,
  ) async {
    await start(tester);
    await press(tester, 'New entry');
    await enter(tester, field('Lemma'), 'kept');
    await press(tester, 'New entry');
    await press(tester, 'Save changes');

    expect(stored().single.lemma, 'kept');
  });

  testWidgets('an empty lemma shows an error and keeps the form', (
    WidgetTester tester,
  ) async {
    await start(tester);
    await press(tester, 'New entry');
    await enter(tester, field('IPA'), 'a');
    await shortcut(tester, LogicalKeyboardKey.keyS);

    expect(find.text('The lemma is empty.'), findsOneWidget);
    await press(tester, 'OK');
    expect(field('Lemma'), findsOneWidget);
    expect(stored(), isEmpty);
  });

  testWidgets('closing with changes asks and can be refused', (
    WidgetTester tester,
  ) async {
    await start(tester);
    await press(tester, 'New entry');
    await enter(tester, field('Lemma'), 'draft');

    final Future<AppExitResponse> refused = tester.binding
        .handleRequestAppExit();
    await tester.pumpAndSettle();
    expect(find.text('Unsaved changes'), findsOneWidget);
    await press(tester, 'Cancel');
    expect(await refused, AppExitResponse.cancel);

    final Future<AppExitResponse> accepted = tester.binding
        .handleRequestAppExit();
    await tester.pumpAndSettle();
    await press(tester, 'Save changes');
    expect(await accepted, AppExitResponse.exit);
    expect(stored().single.lemma, 'draft');
  });

  testWidgets('the start screen offers to create or open a dictionary', (
    WidgetTester tester,
  ) async {
    await tester.pumpWidget(
      PadaApp(bindings: bindings, picker: FixedPicker(path)),
    );
    expect(find.text('Get started with Mauna Pada'), findsOneWidget);
    expect(find.text('Open dictionary'), findsOneWidget);
    expect(find.text('New entry'), findsNothing);

    await press(tester, 'New dictionary');
    expect(find.text('Get started with Mauna Pada'), findsNothing);
    expect(find.text('Open dictionary'), findsNothing);
    expect(find.text('New dictionary'), findsNothing);
  });

  testWidgets('the File menu holds the dictionary and entry actions', (
    WidgetTester tester,
  ) async {
    await start(tester);
    await press(tester, 'File');
    expect(find.text('New dictionary'), findsOneWidget);
    expect(find.text('Open dictionary'), findsOneWidget);
    expect(find.text('Save entry'), findsNothing);
    await tester.sendKeyEvent(LogicalKeyboardKey.escape);
    await tester.pumpAndSettle();

    await press(tester, 'New entry');
    await enter(tester, field('Lemma'), 'from menu');
    await press(tester, 'File');
    await press(tester, 'Save entry');

    expect(stored().single.lemma, 'from menu');
  });

  testWidgets('the title bar controls the window', (WidgetTester tester) async {
    final List<String> calls = recordWindowCalls(tester);
    await start(tester);

    await tester.tap(find.bySemanticsLabel('Minimize'));
    await tester.tap(find.bySemanticsLabel('Maximize'));
    await tester.tap(find.bySemanticsLabel('Close window'));
    await tester.drag(
      find.byKey(const ValueKey<String>('title-drag-area')),
      const Offset(40, 0),
    );
    await tester.drag(
      find.byKey(const ValueKey<String>('resize-southEast')),
      const Offset(20, 20),
    );
    await tester.pumpAndSettle();

    expect(calls, <String>[
      'minimize',
      'toggleMaximize',
      'close',
      'startMove',
      'startResize',
    ]);
  });

  testWidgets('deleting asks first', (WidgetTester tester) async {
    await start(tester);
    await press(tester, 'New entry');
    await enter(tester, field('Lemma'), 'gone');
    await shortcut(tester, LogicalKeyboardKey.keyS);
    await press(tester, 'Delete entry');
    await press(tester, 'Delete');

    expect(find.text('0 entries'), findsOneWidget);
    expect(stored(), isEmpty);
  });
}
