import 'package:file_selector/file_selector.dart';

const XTypeGroup _dictionaries = XTypeGroup(
  label: 'Pada dictionary',
  extensions: <String>['pada'],
);

const XTypeGroup _audio = XTypeGroup(
  label: 'Audio (WAV, MP3, FLAC)',
  extensions: <String>['wav', 'mp3', 'flac', 'WAV', 'MP3', 'FLAC'],
);

class FilePicker {
  const FilePicker();

  Future<String?> newDictionary() async {
    final FileSaveLocation? location = await getSaveLocation(
      acceptedTypeGroups: <XTypeGroup>[_dictionaries],
      suggestedName: 'dictionary.pada',
    );
    return location?.path;
  }

  Future<String?> existingDictionary() async {
    final XFile? file = await openFile(
      acceptedTypeGroups: <XTypeGroup>[_dictionaries],
    );
    return file?.path;
  }

  Future<String?> audio() async {
    final XFile? file = await openFile(
      acceptedTypeGroups: <XTypeGroup>[_audio],
    );
    return file?.path;
  }
}
