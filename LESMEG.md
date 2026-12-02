# TekkMaster – mastering-plugin for hardtekk (VST3 for FL Studio)

Kjede (samme rekkefølge som en typisk Ozone-kjede):

**Input/EQ → Multiband-kompressor (3 bånd) → Imager → Clipper (4x oversampling) → Maximizer (true-peak limiter)**

## Slik får du pluginen inn i FL Studio

Du trenger ikke installere noen utviklerverktøy. GitHub bygger pluginen gratis for deg:

1. Lag en gratis konto på github.com.
2. Lag et nytt repository (f.eks. `TekkMaster`), og last opp **alt innholdet i denne mappen**, også den skjulte mappen `.github`. Det enkleste er GitHub Desktop: dra mappen inn og trykk *Publish*.
3. Gå til fanen **Actions** i repositoryet. Bygget starter av seg selv og tar ca. 10–15 minutter.
4. Når det har fått grønn hake: klikk på bygget og last ned **TekkMaster-Windows-VST3** (eller macOS) under *Artifacts*.
5. Pakk ut zip-filen, og kopier mappen `TekkMaster.vst3` til
   - Windows: `C:\Program Files\Common Files\VST3\`
   - Mac: `/Library/Audio/Plug-Ins/VST3/`
6. I FL Studio: **Options → Manage plugins → Find installed plugins**. Sett en stjerne ved TekkMaster.
7. Legg TekkMaster i den **siste effektplassen på Master-kanalen** i mikseren.

*Vil du heller bygge selv:* installer Visual Studio 2022 (C++) og CMake, og kjør
`cmake -B build -G "Visual Studio 17 2022" -A x64` og deretter `cmake --build build --config Release`.

## Presets (velg øverst til høyre)

| Preset | Bruk | Målt på testmiks (inn: −11 LUFS) |
|---|---|---|
| **Hardtekk Loud** | Standard, høyt uten at det blir grøt | ca. −6,2 LUFS |
| **Hardtekk Extreme** | Maks trøkk for DJ-sett/klubb | ca. −5,8 LUFS |
| **Hardtekk Punch (dynamic)** | Mer luft i kicken, mindre klipping | ca. −6,6 LUFS |
| **Streaming Safe (−1 dBTP)** | Spotify/YouTube-sikker peak | ca. −7,6 LUFS (−0,9 dBTP) |

## Arbeidsflyt for å få det så høyt som mulig uten å ødelegge miksen

1. **Mixen først:** La masterkanalen toppe på ca. **−6 til −3 dBFS** før TekkMaster, uten limiter på master fra før.
2. Velg **Hardtekk Loud**.
3. **Clipper Drive** gir mest volum. Skru opp til kicken begynner å miste "klikket", og trekk så 1–2 dB tilbake. Clipper-meteret bør ligge på **3–6 dB**.
4. **Maximizer Gain** tar resten. Hold Maximizer-reduksjonen under **3–4 dB**. Mer enn det gir pumping.
5. Følg **LUFS-S out**. Den rosa sonen (−7 til −4,5 LUFS) er der moderne hardtekk typisk ligger. Hold måleren der i de høyeste partiene (drop).
6. Slå på **GAIN MATCH** og sammenlign med av/på (bypass). Da hører du om det faktisk blir *bedre* og ikke bare høyere. Slå GAIN MATCH **av** før eksport.
7. Sammenlign med en referanselåt du liker, på samme lydnivå.

## Kontrollene

- **Input**: gain inn i kjeden.
- **Low Cut**: fjerner sub-rumling under kicken (24 dB/okt).
- **Kick Hz / Kick**: low-shelf for sub og trykk i kicken (60–80 Hz er vanlig for hardtekk).
- **Presence** (3,2 kHz): kick-klikket og leads. **Air** (11 kHz): hi-hats og glans.
- **Multiband**: tre bånd (Low / Mid / High) med egne terskler (Thr). Lavbåndet har automatisk tregere attack/release, så kicken ikke pumper. Kortere **Attack** gir mindre transient. Lengre attack gir mer punch.
- **Mono Bass**: alt under crossover-Lo blir mono. Det er viktig på klubbanlegg. La den stå på.
- **Width Hi**: stereobredde for høybåndet (over crossover-Hi).
- **Clipper**: 4x oversamplet soft-clipper. **Softness** 0 = hard, rå clipping. Høyere = rundere.
- **Maximizer**: look-ahead-limiter med true-peak-deteksjon. **Ceiling** −0,3 dB for klubb/DJ, −1,0 dB for streaming.
- True-peak holder seg innenfor ca. 0,15 dB av Ceiling.
- **Latency**: ca. 2,5 ms. Dette meldes til FL Studio og kompenseres automatisk.

## Tips for "syxxsecc-nivå"

Volum i hardtekk kommer mest fra **miksen**, ikke masteren:
- Kicken skal dominere. Sidechain bass og leads hardt mot kicken.
- Klipp kicken allerede på kick-bussen (f.eks. Fruity Soft Clipper), så den ikke spiser hele master-limiteren.
- Hold sub/bass mono og rydd 200–400 Hz.
- Masteren skal bare løfte de siste 4–6 dB.
