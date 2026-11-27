import 'dart:ffi';

import 'package:flutter/widgets.dart';

import 'app.dart';
import 'engine/bindings.dart';
import 'engine/dictionary.dart';

void main(List<String> args) {
  runApp(
    PadaApp(
      bindings: PadaBindings(DynamicLibrary.open(bundledLibraryPath())),
      initialPath: args.isEmpty ? null : args.first,
    ),
  );
}
