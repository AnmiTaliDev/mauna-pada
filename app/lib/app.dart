import 'package:flutter/material.dart';
import 'package:mauna/mauna.dart';

import 'editor/file_picker.dart';
import 'editor/main_screen.dart';
import 'engine/bindings.dart';

class PadaApp extends StatelessWidget {
  const PadaApp({
    super.key,
    required this.bindings,
    this.initialPath,
    this.picker = const FilePicker(),
  });

  final PadaBindings bindings;

  final String? initialPath;

  final FilePicker picker;

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'Mauna Pada',
      debugShowCheckedModeBanner: false,
      theme: MaunaThemeData.light().toMaterialTheme(),
      darkTheme: MaunaThemeData.dark().toMaterialTheme(),
      home: Scaffold(
        body: MainScreen(
          bindings: bindings,
          initialPath: initialPath,
          picker: picker,
        ),
      ),
    );
  }
}
