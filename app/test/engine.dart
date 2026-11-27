import 'dart:ffi';
import 'dart:io';

import 'package:mauna_pada/engine/bindings.dart';

PadaBindings loadEngine() {
  final String path =
      Platform.environment['PADA_LIBRARY'] ??
      '${Directory.current.path}/../engine/build/libpada.so';
  return PadaBindings(DynamicLibrary.open(path));
}
