# 20Q for Game Boy — Version 2

Built from the verified Version 1 credits edition. SELECT toggles Deterministic and Random (the default). Press A to play. Random gives each of the six opening questions for the selected category an equal chance on Question 2. Later turns follow the normal scoring rules. Question 1 asks for Animal, Vegetable, Mineral, Other or Unknown. Up and Down select an answer. A confirms. B on Question 2 returns to the opening choice. Each ordinary question can still affect every target.

Self-play answers Question 1 from its target’s category. Imported web replays use their original sequence. B on the title screen opens the credits.

In Target catalog, press START to search by the beginning of a name, omitting an initial "a", "an" or "the". Left and Right choose a character, A adds it, B erases it, and START opens the first matching entry. Spaces, digits and punctuation are available after the letters.

In the Brain menu during an ordinary question, Import web replay accepts the characters after g= in a web replay link. Press START to load the events as a practice round. B erases a character, or cancels when the entry is empty.

Build with GBDK 4.4.0, Python 3 and python-docx:

    GBDK_HOME=/path/to/gbdk sh full/build.sh

The output is 20Q_v2.gb. Bank 62 contains the title, credits, category screen and category data.
