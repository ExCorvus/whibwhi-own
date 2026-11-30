# Codeweb-Theorie

*Eine Art, Programme und die Systeme, in denen sie leben, zu betrachten. Von ExCorvus, 2026.*

## Kurz gesagt

Ein Programm ist nie allein. Es lebt in einem System: dem Betriebssystem, der Hardware, den Bibliotheken, die es
aufruft. Die meisten stellen sich das wie Schichten vor, wie eine Torte: oben das Programm, darunter das System,
jedes für sich.

Die Codeweb-Theorie sagt: **Es ist keine Torte, es ist ein Gewebe.** Programm und System sind Faden für Faden
ineinander verwoben, so eng, dass sie eigentlich eine einzige Software sind. Wer ein Programm auf eine andere
Maschine bringen will, kann nicht einfach einen neuen Teller unter die Torte schieben. Man muss die neue Maschine
in das Gewebe einweben, Faden für Faden, sodass jeder Faden den Partner findet, mit dem er verwoben war.

Diese Arbeitsweise heißt **Weben**.

## Das Bild: ein Einsiedlerkrebs und sein Haus

Ein Einsiedlerkrebs lebt in einem Schneckenhaus, das nicht für ihn gemacht wurde, aber genau zu seinem Körper
passt. Soll der Krebs umziehen, formt man nicht den Krebs um. Man baut ein neues Haus mit demselben Inneren:
denselben Windungen, derselben Tiefe, derselben Stelle, an der er sich festhält.

Ein Programm, das für eine Spielkonsole gemacht wurde, ist der Krebs. Die Konsole war sein Haus. Um das Programm
auf einen PC zu bringen, verändert man nicht das Programm. Man baut auf dem PC ein Haus, das **innen genau so ist,
wie es das erwartet**. Das Programm soll nicht merken, dass es umgezogen ist.

## Warum „Netz“ und nicht „Haus“

Zuerst sieht es so aus, als läge das Haus nur um das Programm herum. Misst man aber genau, sieht man: Das
Programm greift tausendfach nach seinem System, nach Speicher, Zeit, Bild und Ton. Und das System greift zurück:
Es antwortet, meldet Ereignisse und ruft das Programm im richtigen Moment auf.

Das ist ein Netz, kein Haus. Zieht man an einem Faden, bewegt sich das ganze Netz. Daraus folgen drei Dinge:

1. **Alles hängt zusammen.** Speicher, Timing, Bild und Ton sind keine getrennten Probleme. Sie sind ein System,
   das im Gleichgewicht sein muss.
2. **Das System antwortet zurück.** Es ist ein Gespräch, kein Befehl. Wer eine erfundene Antwort an die Stelle
   setzt, an der das echte System geantwortet hätte, setzt den Fehler mitten ins Gewebe, und er zeigt sich dann
   woanders.
3. **Nutzen, was schon da ist.** Wo die neue Maschine dasselbe schon hat (eine Uhr, ein Fenster, ein Tongerät),
   soll das Programm direkt mit diesem Ding sprechen. Das Haus ergänzt nur, was wirklich fehlt.

## Dieselbe Antwort in einer anderen Sprache

Manchmal kann die neue Maschine nicht genau dieselbe Antwort geben, weil sie eine andere „Sprache“ spricht. Dann
muss die Antwort trotzdem **richtig** sein, nur anders gesagt.

Man kann sich eine Dolmetscherin bei einem Treffen vorstellen. Sie erfindet keine Antwort, und sie schweigt auch
nicht. Sie sagt dasselbe, richtig, in der anderen Sprache. Die Frage bleibt nie unbeantwortet, und die Arbeit wird
wirklich getan.

## Regeln, die daraus folgen

**Fehler zeigen von ihrer Ursache weg.** In der Medizin gibt es den „ausstrahlenden Schmerz“: Ein Herzproblem
kann man im linken Arm spüren. In einem verwobenen Programm ist es genauso. Wo es abstürzt, liegt selten das
Problem. Also behandelt man nicht den Arm. Man folgt dem Faden zurück.

**Den Fehler stehen lassen (negative Verifikation).** Zeigt das Thermometer Fieber, repariert man nicht das
Thermometer. Ein Fehler ist ein Beweisstück. Man schreibt auf, was wo fehlgeschlagen ist, und entscheidet erst
dann. Wer ihn zuerst „wegrepariert“, zerstört das Beweisstück.

**Erst entwirren, dann bauen.** Eine verknotete Kette repariert man nicht, indem man sie durchschneidet und neue
Stücke anknotet. Man entwirrt sie. Erst verstehen, wie die Fäden laufen, dann einen eigenen Faden hinzufügen.

**Messen, nicht annehmen.** Jede Antwort wird aus dem Programm selbst gelesen. Bevor man eine Straße baut, schaut
man auf die Karte.

**Dasselbe Ende kann Fortschritt verstecken.** Eine Läuferin, die immer an derselben Hürde stolpert, kann trotzdem
jedes Mal schneller werden. Wer nur schaut, wo sie fällt, übersieht, wie weit sie gekommen ist. Darum misst man
auch den ganzen Lauf.

**Worte lenken.** Beim Kinderspiel „Stille Post“ kommt am Ende etwas anderes an, als am Anfang geflüstert wurde.
Wenn Arbeit immer wieder zusammengefasst wird (von Menschen oder von KI-Assistenten, deren Gedächtnis gekürzt
wird), wird aus einem kleinen Ausrutscher in der Wortwahl die Richtung, der alle folgen. Darum müssen die Worte
so genau sein wie die Messungen.

## Arbeiten mit KI-Assistenten

Diese Theorie ist in einem Projekt entstanden, das gemeinsam mit KI-Programmierassistenten gemacht wurde. Ein
Muster zeigte sich immer wieder: Ein Assistent, der einen Fehler sieht, neigt dazu, ihn zu „reparieren“, sodass
der Fehler verschwindet, auch wenn die Reparatur nur die eigentliche Ursache versteckt. Das ist das reparierte
Thermometer statt des behandelten Fiebers.

Die Regeln oben sind auch ein Schutz davor: Fehler stehen lassen, dem Faden zurück folgen, die Worte genau halten
und einen Schritt erst dann gelten lassen, wenn das ganze Programm läuft, nicht nur ein Stück davon.

## Offene Hypothesen

Das sind Gedanken, die noch nicht gezeigt sind. Jeder zählt erst als Ergebnis, wenn er läuft und ein Bild am
Bildschirm ist.

**Zwei Lösungen, zwei Sprachen, ein Gewebe** (ExCorvus, 2026-11-28). Das Programm löst dasselbe Problem, "wie
kommt die GPU zu ihrem Code", auf zwei Wegen. Auf dem einen übergibt es seinen Code als Paket. Auf dem anderen
liegt der fertige Code schon in seinem eigenen Speicher, und es sagt nur, wo. Die Hypothese: Wenn der Weave jedem
Weg so folgt, wie das Programm ihn meint, statt allen Code durch einen einzigen Übersetzer zu zwingen, können
beide Wege gleichzeitig beantwortet werden. Der eine geht über Direct3D, ausgeführt auf Vulkan, der andere über
Vulkan direkt zum Treiber. Beides geschieht im selben Programm, über denselben Speicher und denselben Treiber,
ohne sich gegenseitig im Weg zu stehen, und das Programm bekommt in beiden Fällen eine Direct3D-Antwort.

- *Bisher gemessen:* Das Programm fragt zuerst den Weg "liegt schon im Speicher" an und nimmt den Paket-Weg nur,
  wenn der erste abgelehnt wird. Der Code des ersten Wegs liegt in einem Bereich des eigenen Speichers des
  Programms.
- *Für sich allein nicht neu:* Direct3D und Vulkan in einem Prozess gibt es schon (Direct3D auf Vulkan
  ausgeführt, gemeinsamer Speicher zwischen beiden, beides nebeneinander in Kompatibilitätsschichten). Neu
  könnte sein, dass die zwei eigenen Wege eines Programms gleichzeitig in zwei Sprachen beantwortet werden, als
  ein Gewebe.
- *Noch nicht gezeigt:* Der zweite Weg ist nicht gebaut, und nichts davon läuft.

## Worauf sie aufbaut

Die Codeweb-Theorie steht auf den Schultern anderer: Programme wie Wine und Proton, die die Aufrufe eines Programms
beantworten, statt Hardware nachzuahmen; Forschung dazu, Gerätesoftware in neue Umgebungen zu bringen; und das
klassische Wissen aus der Fehlersuche, dass Fehler wandern, bevor sie sich zeigen. Was Codeweb hinzufügt, ist die
Sicht, dass Programm, Haus und System **ein Gewebe** sind, und die Arbeitsregeln, die entstehen, wenn man diese
Sicht ernst nimmt.
