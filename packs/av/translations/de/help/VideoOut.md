# VideoOut

Das Fenster oder der Bildschirm, an dem das Bild das Patch verlässt.

Der Video-Zwilling von SoundOut. Verbinde ein Lumen-Composite, einen VideoMix, ein VideoFX oder einen einfachen VideoPlayer mit seinem Eingang und öffne sein Fenster mit der Bildschirm-Schaltfläche neben dem Screen-Menü, über das Untermenü Videoausgänge oder per Rechtsklick auf das Organism. Als Fenster schwebt es über dem Patcher, während du arbeitest; auf einen Bildschirm geschickt, läuft es dort randlos im Vollbild. Mehrere VideoOut-Organisms sind mehrere Ausgänge, so kann die Show auf einen Projektor gehen, während ein Vorschau-Mix auf deinem eigenen Bildschirm bleibt. Ein Rechtsklick auf das Bild selbst, im Fenster oder im Vollbild auf einem Bildschirm, bietet Screen, Resolution und Scaling, ohne dass du zum Patch zurückmusst.

## Parameter

**Screen** Wohin das Bild geht. Window öffnet ein schwebendes Fenster, das du verschieben und in der Größe ändern kannst; Display 1, Display 2 oder Display 3 übernimmt den angeschlossenen Bildschirm im Vollbild, das ist die Einstellung für den Projektor.

**Fade** Der Master-Fader für den ganzen Ausgang. 0 ist schwarz; fahr ihn per Automation oder mit einem Controller, um die Show auszublenden.

**Preview** Hält die kleine Vorschau im Editor des Organisms aktiv, solange das Ausgabefenster geschlossen ist. Schalte sie aus, um Grafikarbeit zu sparen, wenn du sie nicht brauchst.

Ein Ausgang, der auf einen Bildschirm gestellt ist, öffnet sich beim Laden des Patches von selbst wieder und füllt diesen Bildschirm. Der Patch merkt sich den Bildschirm an seiner Größe, so findet der Ausgang ihn auch dann wieder, wenn die Bildschirme anders nummeriert sind, etwa wenn ein Monitor vor dem Projektor angeschlossen ist. Ist kein Bildschirm dieser Größe angeschlossen oder ist es der Bildschirm, auf dem Humus läuft, öffnet er sich in einem Fenster. Wenn du die Auflösung eines Bildschirms änderst, ändert sich seine Größe: Wähle danach seinen Screen neu. Einer, der auf Window steht, öffnet sich nicht wieder: Im Patch steht nicht, ob sein Fenster offen war, nur wohin es gehen würde.

**OnTop** Hält das Ausgabefenster über den anderen Fenstern, damit ein Klick zurück ins Patch das Bild nicht verdeckt. Standardmäßig an; ein Ausgang, der einen Bildschirm füllt, bleibt immer oben, egal, was hier eingestellt ist.

**Scaling** Wie ein Bild mit anderer Form auf den Bildschirm kommt. Stretch zieht es bis an die Ränder des Bildschirms, sodass ein alter 4:3-Film breit und gestaucht aussieht; Fit zeigt es ganz in seiner eigenen Form, mit schwarzen Balken, wo es nicht hinreicht; Fill behält seine Form und deckt den ganzen Bildschirm, was übersteht, wird abgeschnitten. Das gilt für jedes Video, das diesen Ausgang erreicht, auch über Lumen, VideoMix und VideoFX; ein Bild, das ein Shader zeichnet, hat schon die Form des Bildschirms.

**Resolution** Mit wie vielen Zeilen das Bild gezeichnet wird. Native, der Ausgangswert, zeichnet es Pixel für Pixel in der Größe des Fensters oder Bildschirms, auf dem es liegt, sodass ein größer gezogenes Fenster oder ein 4K-Projektor ein feineres Bild bekommt und die Grafikkarte mehr fordert. 2160p, 1440p, 1080p, 720p und 540p behalten die Form dieses Fensters oder Bildschirms und zeichnen so viele Zeilen, passend gestreckt: eine niedrigere entlastet die Grafikkarte, wenn ein schwerer Patch auf einem großen Bildschirm ruckelt, eine höhere zeichnet mehr Details, als das Fenster zeigt. Alles, was diesen Ausgang erreicht, wird in dieser Größe gezeichnet, Shader und Effekte eingeschlossen.

## Rezept

**Projektor plus Vorschau** Verbinde den Lumen-Ausgang mit zwei VideoOut-Organisms. Stell eines auf Display 2 für den Projektor und lass das andere auf Window auf deinem eigenen Bildschirm, mit Preview an. Weise Fade am Projektor-Ausgang einem Fader zu, damit du den Raum in Schwarz tauchen kannst, ohne den Mix anzufassen.

## Verwandte Organisms

Lumen, VideoMix, VideoPlayer
