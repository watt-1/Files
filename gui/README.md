# Files pro Linux

Prototyp podporuje formát z této opravené verze. Formát neověřuje heslo ani integritu dat. Z úspěšného dokončení nelze usuzovat, že obsah je správný. Prototyp není určen k obnově historických souborů.

## Sestavení a spuštění bez sítě

Použijte zdrojový strom Files na revizi a8094f0381f382ae202cbdeb72478968a27fedf7 s aplikovaným souhrnným patchem Files-GUI.patch. Podadresář Encryptions musí obsahovat zdroje submodulu na revizi d08dc289f8bf0d009f1472e1839480c0b77469c6. Pokud máte samostatnou místní kopii submodulu, můžete jej připravit příkazem:

    git -c protocol.file.allow=always -c submodule.Encryptions.url=/absolutni/cesta/Encryptions submodule update --init

Na Linuxu s G++, GNU Make, Pythonem 3 s Tkinterem a dostupným displejem spusťte z kořene projektu:

    make -B gui/worker
    /usr/bin/python3 gui/files_gui.py

V okně vyberte operaci, vstup a nový cílový soubor. Heslo se kóduje jako UTF-8 (1–32 bajtů). Původní algoritmus doplňuje krátká hesla znakem 0. Akce Zrušit nebo zavření okna před zveřejněním výstupu výsledek zahodí.

## Ověření

    make clean && make -s -j2
    python3 test_padding.py
    make -B gui/worker
    /usr/bin/python3 gui/test_gui.py -v

Pro test okna musí být nastaven funkční DISPLAY (například z Xvfb). Bez něj se test okna přeskočí. Testy vytvářejí pouze dočasné syntetické soubory. Grafické testy nahrazují návratové hodnoty dialogů pro výběr cest.

Cíl musí podporovat anonymní dočasný soubor O_TMPFILE a jeho připojení přes pevný odkaz; nutný je také /proc/self/fd. Nepodporovaný disk vyvolá chybu. Výstup se objeví až po dokončení zápisu a pouze pod dosud neobsazeným názvem. Data se zpracovávají v paměti, proto velikost souboru omezuje dostupná RAM. Program nezaručuje bezpečné smazání hesla z paměti.
