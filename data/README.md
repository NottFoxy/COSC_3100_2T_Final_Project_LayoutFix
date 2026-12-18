# Dictionary source

The English and Russian word lists come from Hermit Dave's [FrequencyWords](https://github.com/hermitdave/FrequencyWords) project (2018 lists based on OpenSubtitles2018).

- [English list](https://github.com/hermitdave/FrequencyWords/blob/master/content/2018/en/en_50k.txt)
- [Russian list](https://github.com/hermitdave/FrequencyWords/blob/master/content/2018/ru/ru_50k.txt)
- License: [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)

The lists were changed as follows:

- Keep unique lowercase words with up to 30 letters.
- Keep only the allowed single-letter words (a, i; а, в, и, к, о, с, у, я).
- Convert word counts to weights between 20 and 70 using a logarithmic scale.

The generated lists contain 46,693 English and 48,225 Russian entries. The core dictionary adds the remaining words. The generated dictionary files are shared under CC BY-SA 4.0. This license applies to the dictionary data, not the C++ engine.

To rebuild the lists, download both source files into one folder and run:

```bash
python3 tools/generate_dictionary.py PATH_TO_LISTS
```

The evaluation files contain selected test examples.
