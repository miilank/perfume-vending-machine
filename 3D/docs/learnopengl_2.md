# Teorija: 3D grafika

Ovaj fajl sadrži teoriju koja je nova u 3D projektu. Osnove OpenGL-a (VBO/VAO/EBO, šejderi, uniforme, teksture) objašnjene su u [learnopengl_1.md](../../2D/docs/learnopengl_1.md).

## Sadržaj

- [Od 2D do 3D](#od-2d-do-3d)
- [Vektori](#vektori)
  - [Dužina i normalizacija](#dužina-i-normalizacija)
  - [Skalarni proizvod](#skalarni-proizvod)
  - [Vektorski proizvod](#vektorski-proizvod)
- [Matrice](#matrice)
  - [Množenje matrica](#množenje-matrica)
  - [Jedinična matrica](#jedinična-matrica)
- [Transformacije](#transformacije)
  - [Homogene koordinate](#homogene-koordinate)
  - [Skaliranje](#skaliranje)
  - [Translacija](#translacija)
  - [Rotacija](#rotacija)
  - [Kombinovanje transformacija](#kombinovanje-transformacija)
  - [GLM](#glm)
- [Koordinatni sistemi](#koordinatni-sistemi)
  - [Model, pogled, projekcija](#model-pogled-projekcija)
  - [Ortografska projekcija](#ortografska-projekcija)
  - [Perspektivna projekcija](#perspektivna-projekcija)
  - [Perspektivno deljenje](#perspektivno-deljenje)
- [Dubinski bafer](#dubinski-bafer)
- [Odstranjivanje naličja](#odstranjivanje-naličja)
  - [Redosled temena](#redosled-temena)
- [Kamera](#kamera)
  - [Kretanje kamere](#kretanje-kamere)
  - [Uglovi skretanja i nagiba](#uglovi-skretanja-i-nagiba)
  - [Zum](#zum)
- [Osvetljenje](#osvetljenje)
  - [Boje](#boje)
  - [Normale](#normale)
  - [Phong model](#phong-model)
  - [Normalna matrica](#normalna-matrica)
  - [Materijali](#materijali)
  - [Mape osvetljenja](#mape-osvetljenja)
  - [Vrste izvora svetlosti](#vrste-izvora-svetlosti)
- [Modeli](#modeli)
  - [Format OBJ i MTL](#format-obj-i-mtl)
  - [Assimp](#assimp)
  - [Mesh i Model](#mesh-i-model)
- [Providnost u 3D](#providnost-u-3d)
  - [Redosled crtanja](#redosled-crtanja)
  - [Bilbordi](#bilbordi)
- [Dodatne tehnike](#dodatne-tehnike)
  - [Valjak i normale](#valjak-i-normale)
  - [Pogađanje objekta pogledom](#pogađanje-objekta-pogledom)
  - [Kolizija](#kolizija)
- [Natpis preko 3D scene](#natpis-preko-3d-scene)

## Od 2D do 3D

U 2D projektu vertex šejder je sam pretvarao piksele u NDC:

```glsl
vec2 pixel = uPos + aPos * uSize;
vec2 ndc = pixel / uScreen * 2.0 - 1.0;
gl_Position = vec4(ndc, 0.0, 1.0);
```

To je radilo jer je sve ležalo u jednoj ravni, a dubina (z) je uvek bila 0. U 3D se objekti nalaze ispred i iza jedni drugih, gledaju se iz kamere koja se pomera, i bliži objekti treba da izgledaju veće. Jedna formula to više ne može da pokrije, pa se posao deli na **tri matrice**:

```glsl
gl_Position = projection * view * model * vec4(aPos, 1.0);
```

| | 2D projekat | 3D projekat |
|---|---|---|
| Pozicija temena | `vec2`, z je uvek 0 | `vec3` |
| Postavljanje objekta | `uPos` i `uSize` u pikselima | **model** matrica (pomeranje, rotacija, skaliranje) |
| Odakle se gleda | odozgo, uvek isto | **view** matrica (kamera) |
| Pretvaranje u NDC | formula piksel → NDC | **projection** matrica + perspektivno deljenje |
| Šta je ispred | redosled crtanja | **dubinski bafer** |
| Boja | tekstura × tint | tekstura × **osvetljenje** |

Sve što je objašnjeno u [learnopengl_1.md](../../2D/docs/learnopengl_1.md) važi i dalje: VBO, VAO, EBO, šejderi, uniforme, teksture i blending rade isto. Novo je ono što stoji između temena i ekrana, a to su matrice. Za matrice su potrebni vektori.

## Vektori

**Vektor** ima smer i dužinu. U 3D se zapisuje sa tri broja, po jedan za svaku osu:

```cpp
glm::vec3 v(1.0f, 2.0f, 0.0f);   // 1 udesno, 2 nagore, 0 ka posmatraču
```

Isti zapis služi za dve različite stvari:
- **pravac**, npr. „svetlost pada nadole“ je `(0, -1, 0)`,
- **tačku**, npr. pozicija lampe `(0, 3, 0)`. Tačka je vektor od koordinatnog početka do te tačke.

Osnovne operacije rade se komponentu po komponentu:

```
(1, 2, 3) + (4, 5, 6) = (5, 7, 9)      sabiranje
(4, 5, 6) - (1, 2, 3) = (3, 3, 3)      oduzimanje
2 * (1, 2, 3)        = (2, 4, 6)      množenje brojem
-(1, 2, 3)           = (-1, -2, -3)   suprotan smer
```

**Razlika dve tačke je vektor od jedne do druge.** `B - A` je vektor koji ide od A ka B. Ovo se stalno koristi, npr. smer od površine ka svetlu je `lightPos - fragPos`.

### Dužina i normalizacija

Dužina vektora računa se Pitagorinom teoremom:

```
|v| = sqrt(x*x + y*y + z*z)

|(3, 4, 0)| = sqrt(9 + 16 + 0) = 5
```

**Normalizacija** je deljenje vektora njegovom dužinom. Dobija se **jedinični vektor**: isti smer, dužina tačno 1.

```
(3, 4, 0) / 5 = (0.6, 0.8, 0)
```

Jedinični vektor se koristi kad je bitan samo smer, a ne dužina: smer svetla, smer kamere, normale. Mnoge formule (skalarni proizvod, osvetljenje) daju tačan rezultat samo sa jediničnim vektorima.

```cpp
float d = glm::length(v);
glm::vec3 n = glm::normalize(v);
```

U GLSL-u su to iste funkcije: `length(v)` i `normalize(v)`.

### Skalarni proizvod

Skalarni proizvod (dot product) dva vektora daje **jedan broj**:

```
v · k = vx*kx + vy*ky + vz*kz = |v| * |k| * cos(θ)
```

gde je θ ugao između vektora. Ako su oba vektora jedinična, dužine su 1, pa je **skalarni proizvod jednak kosinusu ugla**:

| Ugao | cos | Šta znači |
|---|---|---|
| 0° | 1 | isti smer |
| 90° | 0 | normalni (pod pravim uglom) |
| 180° | -1 | suprotni smerovi |

Primer: `(1, 0, 0) · (0, 1, 0) = 0`, jer x-osa i y-osa stoje pod pravim uglom.

Zato se skalarni proizvod koristi kad treba izmeriti **koliko su dva smera slična**. Najvažnija primena je osvetljenje: što je površina okrenutija ka svetlu, to je svetlija (vidi [Phong model](#phong-model)).

```cpp
float c = glm::dot(a, b);     // GLSL: dot(a, b)
```

### Vektorski proizvod

Vektorski proizvod (cross product) postoji samo u 3D. Od dva vektora daje **treći vektor koji je normalan na oba**:

```
a × b = (ay*bz - az*by,
         az*bx - ax*bz,
         ax*by - ay*bx)

(1, 0, 0) × (0, 1, 0) = (0, 0, 1)     x × y = z
```

Smer rezultata određuje **pravilo desne ruke**: kažiprst pokazuje smer `a`, srednji prst smer `b`, a palac pokazuje smer `a × b`. **Redosled je bitan:** `b × a` daje suprotan smer od `a × b`.

Primene:
- **normala trougla**: vektorski proizvod dve ivice trougla je vektor normalan na trougao,
- **kamera**: od smera gledanja i smera „gore“ dobija se smer „desno“ (vidi [Kamera](#kamera)).

```cpp
glm::vec3 c = glm::cross(a, b);   // GLSL: cross(a, b)
```

## Matrice

**Matrica** je pravougaona tabela brojeva. Matrica sa m redova i n kolona je dimenzija m×n:

```
| 1 2 3 |
| 4 5 6 |     matrica 2×3
```

Sabiranje matrica i množenje brojem rade se element po element, kao kod vektora. Ono što matrice čini korisnim je **množenje matrica**.

### Množenje matrica

Dve matrice mogu da se pomnože samo ako je **broj kolona leve jednak broju redova desne**. Element rezultata u redu i i koloni j je skalarni proizvod i-tog reda leve i j-te kolone desne matrice:

```
| 1 2 |   | 5 6 |   | 1*5 + 2*7   1*6 + 2*8 |   | 19 22 |
| 3 4 | · | 7 8 | = | 3*5 + 4*7   3*6 + 4*8 | = | 43 50 |
```

Dve stvari su bitne:
- **Množenje matrica nije komutativno:** `A · B` u opštem slučaju nije isto što i `B · A`. Zato je redosled transformacija bitan (vidi [Kombinovanje transformacija](#kombinovanje-transformacija)).
- **Matrica puta vektor** daje novi vektor. Vektor je samo matrica sa jednom kolonom. Ako matrica opisuje transformaciju (npr. rotaciju), proizvod je transformisani vektor. **Na ovome počiva cela 3D grafika:** svako teme objekta pomnoži se matricom i dobije svoj novi položaj.

### Jedinična matrica

**Jedinična matrica** ima jedinice na glavnoj dijagonali, a nule svuda drugde:

```
| 1 0 0 0 |   | x |   | x |
| 0 1 0 0 | · | y | = | y |
| 0 0 1 0 |   | z |   | z |
| 0 0 0 1 |   | 1 |   | 1 |
```

Kad se vektor pomnoži jediničnom matricom, ostaje isti. To je matrica koja „ne radi ništa“ i od nje se kreće kad se pravi transformacija:

```cpp
glm::mat4 model = glm::mat4(1.0f);   // jedinična matrica
```

## Transformacije

**Transformacija** je matrica kojom se množi svako teme objekta da bi se objekat pomerio, okrenuo ili promenio veličinu. Postoje tri osnovne: skaliranje, translacija i rotacija. Pre njih treba objasniti zašto se koristi **četvrta koordinata**.

### Homogene koordinate

Matrica 3×3 može da skalira i rotira, ali **ne može da pomeri** tačku, jer množenjem ne može da doda konstantu. Zato se svaka tačka zapisuje sa četiri broja, `(x, y, z, w)`, a matrice su 4×4. Četvrta koordinata **w** se zove homogena koordinata:

- **tačka** ima `w = 1`, pa na nju deluje translacija,
- **pravac** ima `w = 0`, pa na njega translacija ne deluje. To je ispravno, jer smer „nadole“ ostaje „nadole“ bez obzira gde se objekat nalazi.

Zato vertex šejder od pozicije pravi `vec4(aPos, 1.0)`. Koordinata w kasnije ima i drugu ulogu, u perspektivi (vidi [Perspektivno deljenje](#perspektivno-deljenje)).

### Skaliranje

Skaliranje menja veličinu objekta. Na dijagonali su faktori za svaku osu:

```
| Sx 0  0  0 |   | x |   | Sx*x |
| 0  Sy 0  0 | · | y | = | Sy*y |
| 0  0  Sz 0 |   | z |   | Sz*z |
| 0  0  0  1 |   | 1 |   |  1   |
```

- **Uniformno** skaliranje ima isti faktor za sve ose, pa se oblik ne menja, samo veličina.
- **Neuniformno** skaliranje ima različite faktore. Npr. kocka 1×1×1 skalirana sa `(0.9, 1.8, 0.7)` postaje kućište mašine. Ovo menja oblik, pa utiče i na normale (vidi [Normalna matrica](#normalna-matrica)).

Skaliranje uvek ide **u odnosu na koordinatni početak**. Ako objekat nije centriran u (0, 0, 0), skaliranjem se i pomera.

### Translacija

Translacija pomera objekat. Pomeraj je u poslednjoj koloni:

```
| 1 0 0 Tx |   | x |   | x + Tx |
| 0 1 0 Ty | · | y | = | y + Ty |
| 0 0 1 Tz |   | z |   | z + Tz |
| 0 0 0 1  |   | 1 |   |   1    |
```

Ovde se vidi zašto je potrebno `w = 1`: Tx se množi sa w i tako dodaje x-koordinati. Kad je `w = 0` (pravac), pomeraj se pomnoži nulom i ne dodaje se.

### Rotacija

Rotacija okreće objekat za neki ugao oko neke ose. Uglovi se zadaju u **radijanima**, pa se stepeni pretvaraju sa `glm::radians(stepeni)`:

```
180° = π rad,   90° = π/2 rad,   1 rad ≈ 57.3°
```

Matrica rotacije oko z-ose (oko y i x ose izgleda slično, samo su sinusi i kosinusi u drugim redovima i kolonama):

```
| cos θ  -sin θ  0  0 |
| sin θ   cos θ  0  0 |
|   0       0    1  0 |
|   0       0    0  1 |
```

U praksi se ova matrica ne piše ručno, nego se koristi `glm::rotate`, kome se daju ugao i osa:

```cpp
model = glm::rotate(model, glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f));  // 45° oko y-ose
```

- Osa mora biti **jedinični vektor**.
- Pozitivan ugao okreće **suprotno od kazaljke na satu** kad se gleda sa pozitivnog kraja ose ka početku (pravilo desne ruke: palac u smeru ose, prsti pokazuju smer okretanja).
- I rotacija ide **oko koordinatnog početka**. Objekat koji nije u početku ne okreće se oko sebe, nego kruži oko početka.

> [!NOTE]
> **Gimbal lock**
>
> Kad se objekat okreće sa tri uzastopne rotacije oko x, y i z ose (Ojlerovi uglovi), za neke uglove dve ose se poklope i jedan stepen slobode se izgubi. To se zove **gimbal lock**. Rešenje su **kvaternioni**, koje GLM takođe ima (`glm::quat`). Za projekat sa jednostavnim okretanjima oni nisu potrebni.

### Kombinovanje transformacija

Više transformacija se spaja u jednu matricu množenjem. Uobičajen redosled je:

```
model = T · R · S
```

Kad se teme pomnoži ovom matricom, `model · v = T · (R · (S · v))`, transformacije se primenjuju **zdesna nalevo**: prvo skaliranje, pa rotacija, pa translacija.

Zašto baš tim redom:
- **Skaliranje prvo**, dok je objekat još u početku. Kad bi išlo posle translacije, skalirao bi se i pomeraj, pa bi se objekat pomerio na pogrešno mesto.
- **Rotacija pre translacije**, da se objekat okrene oko svog centra. Kad bi rotacija išla posle translacije, objekat bi kružio oko koordinatnog početka.

> [!NOTE]
> **Lokalne i globalne ose**
>
> Kad se objekat okreće postepeno, npr. za mali ugao svaki frame dok je taster pritisnut, bitno je sa koje strane se nova rotacija množi:
>
> ```cpp
> model = glm::rotate(model, ugao, osa);                    // model = model · R  → oko SVOJIH (lokalnih) osa
> model = glm::rotate(glm::mat4(1.0f), ugao, osa) * model;  // model = R · model  → oko osa SVETA (globalnih)
> ```
>
> `glm::rotate(model, ...)` dodaje rotaciju **sa desne strane**, pa ona deluje prva, dok je objekat još u svom lokalnom prostoru: objekat se okreće oko svojih osa, koje su se i same zarotirale prethodnim okretanjima. Množenje **sa leve strane** deluje poslednje, posle svih ranijih transformacija, pa se objekat okreće oko osa sveta. Razlika se vidi kad se kocka okreće oko dve ose naizmenično.

Ponekad je baš to kruženje ono što treba. **Okretanje oko neke druge tačke P** dobija se tako što se P privremeno dovede u početak:

```
model = T(P) · R · T(-P)
```

Čita se zdesna: pomeri tako da P bude u početku, okreni, vrati nazad. Isto se dobija kad se objekat prvo pomeri na udaljenost od centra, pa se rotira:

```cpp
// bočica kruži oko tačke center, na udaljenosti radius
model = glm::translate(glm::mat4(1.0f), center);
model = glm::rotate(model, angle, glm::vec3(0.0f, 1.0f, 0.0f));
model = glm::translate(model, glm::vec3(radius, 0.0f, 0.0f));
```

### GLM

**GLM** (OpenGL Mathematics) je biblioteka za vektore i matrice, napravljena po uzoru na GLSL. Sastoji se samo od header fajlova, pa nema šta da se kompajlira ni linkuje. Potrebna su tri zaglavlja:

```cpp
#include <glm/glm.hpp>                    // vec3, vec4, mat4
#include <glm/gtc/matrix_transform.hpp>   // translate, rotate, scale, perspective, lookAt
#include <glm/gtc/type_ptr.hpp>           // value_ptr
```

**Matrica se pravi kao jedinična.** Od verzije 0.9.9 `glm::mat4` bez argumenta više nije jedinična matrica, nego matrica nula, pa se uvek piše `glm::mat4(1.0f)`.

```cpp
glm::mat4 model = glm::mat4(1.0f);
model = glm::translate(model, glm::vec3(0.5f, 0.0f, 0.0f));
model = glm::rotate(model, glm::radians(30.0f), glm::vec3(0.0f, 0.0f, 1.0f));
model = glm::scale(model, glm::vec3(0.5f, 0.5f, 0.5f));
```

Svaka GLM funkcija **množi postojeću matricu sa desne strane** novom transformacijom. Kod iznad zato pravi `T · R · S`. Pišu se redom translacija, rotacija, skaliranje, a na teme deluju obrnuto: prvo skaliranje, pa rotacija, pa translacija.

Matrica se šalje šejderu kao uniforma:

```cpp
glUniformMatrix4fv(glGetUniformLocation(shader.ID, "model"), 1, GL_FALSE, glm::value_ptr(model));
```

- `1`: šalje se jedna matrica,
- `GL_FALSE`: matricu ne treba transponovati. GLM, kao i OpenGL, čuva matrice po kolonama (column-major), pa su redosledi isti,
- `glm::value_ptr(model)`: pokazivač na 16 brojeva matrice.

U šejder klasi je zgodno dodati funkciju, kao `setVec2` u 2D projektu:

```cpp
void Shader::setMat4(const char* name, const glm::mat4& m)
{
    glUniformMatrix4fv(glGetUniformLocation(ID, name), 1, GL_FALSE, glm::value_ptr(m));
}
```

U vertex šejderu matrica je `uniform mat4`, a teme se njom množi:

```glsl
uniform mat4 model;

void main()
{
    gl_Position = model * vec4(aPos, 1.0);
}
```

## Koordinatni sistemi

Teme na putu do ekrana prolazi kroz pet koordinatnih sistema. Svaki prelaz radi jedna matrica ili sam OpenGL:

```
lokalni prostor   ──model──▶   svet   ──view──▶   pogled   ──projection──▶   clip
                                                                              │
                                                       perspektivno deljenje  ▼
ekran   ◀──viewport──   NDC (-1 do 1)
```

1. **Lokalni prostor**: koordinate objekta u odnosu na njegov centar. Kocka je od -0.5 do 0.5, model bočice ima svoje koordinate iz fajla.
2. **Svet**: gde se objekat nalazi u sceni. Sve kocke koje čine mašinu dele isti svet.
3. **Pogled**: scena viđena iz kamere. Kamera je u (0, 0, 0) i gleda niz negativnu z-osu.
4. **Clip prostor**: posle projekcije. Ovde OpenGL odseca sve što je van vidnog polja.
5. **NDC i ekran**: posle perspektivnog deljenja koordinate su od -1 do 1, a viewport ih preslikava u piksele, kao u 2D.

### Model, pogled, projekcija

Tri matrice, tri koraka:

```
V_clip = projection · view · model · V_lokalno
```

I ovo se čita zdesna nalevo: prvo model, pa view, pa projection.

- **model**: postavlja objekat u svet (skaliranje, rotacija, translacija). Svaki objekat ima svoju.
- **view**: postavlja kameru. U OpenGL-u kamera ne postoji, pa se umesto pomeranja kamere ceo svet pomera u suprotnom smeru. Kamera pomerena za 3 unazad isto je što i svet pomeren za 3 unapred.
- **projection**: pravi perspektivu i određuje šta je u vidnom polju.

OpenGL koristi **desni koordinatni sistem**: x raste udesno, y nagore, a z raste **ka posmatraču**, iz ekrana. Kamera gleda u smeru **-z**. Zato se za pogled „sa 3 jedinice udaljenosti“ scena pomera u -z:

```cpp
glm::mat4 view = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -3.0f));
```

Vertex šejder:

```glsl
#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
```

U C++-u se `view` i `projection` postave jednom po frame-u, a `model` pre crtanja svakog objekta, isto kao `uPos` i `uSize` u 2D projektu.

### Ortografska projekcija

Ortografska projekcija definiše **kutiju**: sve što je unutar kutije vidi se, ostalo se odseca. Udaljenost ne utiče na veličinu, pa paralelne linije ostaju paralelne:

```cpp
glm::mat4 projection = glm::ortho(left, right, bottom, top, near, far);
glm::mat4 projection = glm::ortho(0.0f, 1920.0f, 0.0f, 1080.0f, -1.0f, 1.0f);  // koordinate u pikselima
```

Ne izgleda kao stvaran pogled, ali je zgodna za tehničke crteže i za 2D elemente preko 3D scene (vidi [Natpis preko 3D scene](#natpis-preko-3d-scene)).

### Perspektivna projekcija

Perspektivna projekcija definiše **zarubljenu piramidu** (frustum), pa udaljeni objekti izgledaju manji, kao u stvarnosti:

```cpp
glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)width / (float)height, 0.1f, 100.0f);
```

- **fov** (field of view): ugao vidnog polja. 45° izgleda prirodno, veći ugao daje širi pogled, a manji „zumira“.
- **aspect**: odnos širine i visine ekrana. Ako nije tačan, slika se razvuče.
- **near** i **far**: najbliža i najdalja udaljenost koja se vidi. Sve bliže od `near` ili dalje od `far` se odseca.

`near` ne treba stavljati preblizu nuli (npr. 0.001). Dubinski bafer tada gubi preciznost na daljini (vidi [Dubinski bafer](#dubinski-bafer)).

### Perspektivno deljenje

Perspektivna matrica u koordinatu **w** upisuje udaljenost temena od kamere. Posle vertex šejdera OpenGL **sam** deli x, y i z sa w:

```
NDC = (x / w, y / w, z / w)
```

Što je teme dalje, w je veće, pa su x i y posle deljenja manji, odnosno teme je bliže centru ekrana. **Tako nastaje perspektiva.** Primer: dve tačke sa istim x = 1, jedna sa w = 1, druga sa w = 2. Posle deljenja prva je na x = 1, a druga na x = 0.5.

Kod ortografske projekcije w ostaje 1, pa deljenje ništa ne menja.

## Dubinski bafer

Bez posebnog podešavanja, OpenGL crta trouglove redom kojim stižu, pa kasnije nacrtan trougao prekrije ranije nacrtan, čak i kad je iza njega. Kocka bi izgledala kao da je izvrnuta: zadnje strane bi prekrivale prednje.

**Dubinski bafer** (z-buffer) za svaki piksel pamti **dubinu** najbližeg do sada nacrtanog fragmenta, kao broj od 0 (najbliže) do 1 (najdalje). Pre nego što upiše fragment, OpenGL uradi **test dubine**: uporedi dubinu novog fragmenta sa onom u baferu. Ako je novi bliži, upisuje boju i novu dubinu. Ako je dalji, fragment se odbacuje.

```cpp
glEnable(GL_DEPTH_TEST);                               // jednom, pre petlje
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);    // na početku svakog frame-a
```

Dubinski bafer se briše svaki frame, isto kao bafer boja. Inače bi dubine iz prethodnog frame-a blokirale novo crtanje. GLFW podrazumevano pravi dubinski bafer od 24 bita, pa ga ne treba posebno tražiti.

**Funkcija poređenja** se bira sa `glDepthFunc`. Podrazumevana je `GL_LESS`:

| Funkcija | Fragment prolazi kad je njegova dubina |
|---|---|
| `GL_ALWAYS` | uvek (isto kao da je test isključen) |
| `GL_NEVER` | nikad |
| `GL_LESS` | manja od upisane (podrazumevano) |
| `GL_LEQUAL` | manja ili jednaka |
| `GL_EQUAL` | jednaka |
| `GL_GREATER` | veća |
| `GL_GEQUAL` | veća ili jednaka |
| `GL_NOTEQUAL` | različita |

**Samo čitanje dubine:** `glDepthMask(GL_FALSE)` ostavlja test uključen, ali fragmenti više ne upisuju svoju dubinu. Koristi se za providne objekte (vidi [Providnost u 3D](#providnost-u-3d)). `glDepthMask(GL_TRUE)` vraća upisivanje.

**Preciznost nije ravnomerna.** Posle perspektivnog deljenja dubina ne raste linearno sa udaljenošću: blizu kamere je preciznost velika, a daleko mala. Kad su dve površine skoro na istoj dubini, bafer ne može da odluči koja je ispred, pa se naizmenično prekrivaju i trepere. To se zove **z-fighting**. Rešenja:
- ne stavljati dve površine na istu dubinu (npr. natpis na mašini pomeriti malo ispred kućišta),
- `near` ravan ne stavljati preblizu (0.1 je dobra vrednost),
- ne stavljati `far` dalje nego što treba.

**Uključivanje i isključivanje tasterom** je samo menjanje stanja, kao u mašini stanja iz [learnopengl_1.md](../../2D/docs/learnopengl_1.md#mašina-stanja-kontekst):

```cpp
bool depthTest = true;

// u keyboardCallback, na pritisak tastera
depthTest = !depthTest;
if (depthTest) glEnable(GL_DEPTH_TEST);
else           glDisable(GL_DEPTH_TEST);
```

## Odstranjivanje naličja

Zatvoren objekat, npr. kocka, uvek ima stranice okrenute ka posmatraču i stranice okrenute od njega. Ove druge se ne vide, jer ih prednje prekrivaju. **Odstranjivanje naličja** (face culling) ih uopšte ne crta: OpenGL ih odbaci pre fragment šejdera. Za zatvorene objekte to štedi više od polovine poziva fragment šejdera.

```cpp
glEnable(GL_CULL_FACE);   // uključi
glCullFace(GL_BACK);      // šta se odbacuje: GL_BACK (podrazumevano), GL_FRONT ili GL_FRONT_AND_BACK
glFrontFace(GL_CCW);      // šta je prednja strana: GL_CCW (podrazumevano) ili GL_CW
```

Da bi znao šta je prednja, a šta zadnja strana, OpenGL gleda **redosled temena**.

### Redosled temena

Svaki trougao je zadat sa tri temena u nekom redosledu. Gledano na ekranu, ta tri temena idu ili **suprotno od kazaljke na satu** (CCW, counter-clockwise) ili **u smeru kazaljke** (CW, clockwise):

```
       2                      1
      ╱ ╲                    ╱ ╲
     ╱   ╲                  ╱   ╲
    0 ─── 1                0 ─── 2

  0 → 1 → 2: CCW          0 → 1 → 2: CW
```

Redosled se određuje **posle projekcije, onako kako ga vidi posmatrač**. Trik je u ovome: trougao zadat kao CCW, kad se okrene leđima ka kameri, na ekranu izgleda kao CW. Zato je dovoljno sva temena zadati CCW **gledano spolja**, pa:
- stranice okrenute ka kameri na ekranu ostaju CCW, odnosno prednje su i crtaju se,
- stranice okrenute od kamere na ekranu postaju CW, odnosno zadnje su i odbacuju se.

Pravilo za pravljenje tela u kodu: **svaku stranu gledati spolja i temena njenih trouglova zadati suprotno od kazaljke na satu.** Primer za prednju stranu kocke (z = 0.5), gledanu spreda:

```
   3 (-0.5, 0.5)  ──────  2 (0.5, 0.5)
        │                      │
   0 (-0.5,-0.5)  ──────  1 (0.5,-0.5)

trouglovi: 0, 1, 2   i   0, 2, 3      (oba CCW)
```

Ovo je isti redosled kao kod kvadrata u 2D projektu, pa je i on već ispravno zadat.

> [!NOTE]
> **Kada odstranjivanje naličja ne menja sliku**
>
> Kad je test dubine uključen, zadnje strane su ionako prekrivene prednjim. Culling tada odbacuje samo ono što se i onako ne vidi, pa slika treba da ostane **potpuno ista**. To važi samo ako su ispunjena dva uslova:
>
> 1. **Svi trouglovi imaju ispravan redosled.** Ako je samo jedan trougao zadat obrnuto, culling ga smatra zadnjim i odbaci ga, pa u objektu ostane rupa. Razlika se odmah vidi.
> 2. **Tela su zatvorena** i kamera ne ulazi u njih. Kod otvorenog tela (npr. kutija bez jedne strane) kroz otvor se vidi unutrašnjost, a unutrašnje strane su zadnje, pa ih culling odbaci.
>
> **Provera za svako konveksno telo (kocka, kutija):** isključi test dubine, a uključi culling. Ako je redosled svuda ispravan, telo izgleda ispravno i bez testa dubine, jer kod konveksnog tela culling sam ukloni sve što je pozadi. Ako neka strana nedostaje ili se vidi unutrašnjost, ta strana ima pogrešan redosled.

## Kamera

OpenGL nema kameru. Kamera je samo **view matrica** koja pomera ceo svet tako da izgleda kao da se kamera pomerila. Kamera je opisana sa tri stvari:

- **pozicija** (`cameraPos`): gde se kamera nalazi,
- **smer gledanja** (`cameraFront`): jedinični vektor kuda gleda,
- **gore** (`cameraUp`): koji smer je za kameru „nagore“.

Iz njih se vektorskim proizvodom dobija smer **desno**:

```cpp
glm::vec3 right = glm::normalize(glm::cross(cameraFront, cameraUp));
```

Od pozicije, tačke u koju se gleda i smera „gore“ GLM pravi view matricu funkcijom **lookAt**:

```cpp
glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
```

`lookAt` iznutra napravi tri međusobno normalne ose kamere (desno, gore, unazad), pa svet zarotira tako da se one poklope sa x, y i z osom, i pomeri ga za `-cameraPos`.

Kamera koja stalno gleda u jednu tačku, npr. u centar mašine, dobija se kad se kao druga tačka da ta tačka:

```cpp
glm::mat4 view = glm::lookAt(cameraPos, machineCenter, glm::vec3(0.0f, 1.0f, 0.0f));
```

### Kretanje kamere

Kretanje napred i nazad ide po smeru gledanja, a levo i desno po vektoru „desno“:

```cpp
float speed = 2.5f * deltaTime;
if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cameraPos += speed * cameraFront;
if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cameraPos -= speed * cameraFront;
if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
```

- Kamera može da se kreće i **po podu**, kao u igrici: smer gledanja se spusti na ravan xz, pa pogled nagore ili nadole ne menja visinu kamere ni brzinu kretanja. Za levo i desno koristi se isti smer zarotiran za 90° (zamenjene koordinate, jedna sa promenjenim znakom):
  ```cpp
  cameraPos += speed * glm::normalize(glm::vec3(at.x, 0.0f, at.z));    // napred
  cameraPos -= speed * glm::normalize(glm::vec3(-at.z, 0.0f, at.x));   // levo
  ```
- Ovde se koristi **polling** (`glfwGetKey` svaki frame), a ne callback, jer kamera treba da se kreće sve dok je taster pritisnut (vidi [Callback i polling](../../2D/docs/learnopengl_1.md#callback-i-polling)).
- **deltaTime** je vreme od prošlog frame-a. Brzina se množi njime da bi kretanje bilo isto brzo bez obzira na broj frame-ova u sekundi: na 75 FPS kamera se pomera 75 puta po malo, na 30 FPS 30 puta po više, a za sekundu pređe isti put.

**Kamera koja kruži oko objekta** (orbitalna kamera) nema svoj `cameraFront`, nego poziciju na sferi oko centra, zadatu sa dva ugla i poluprečnikom:

```cpp
cameraPos.x = center.x + radius * cos(glm::radians(pitch)) * cos(glm::radians(yaw));
cameraPos.y = center.y + radius * sin(glm::radians(pitch));
cameraPos.z = center.z + radius * cos(glm::radians(pitch)) * sin(glm::radians(yaw));
glm::mat4 view = glm::lookAt(cameraPos, center, glm::vec3(0.0f, 1.0f, 0.0f));
```

Formula je ista kao za smer gledanja u sledećem odeljku, samo se dobijeni smer koristi kao pozicija na sferi.

### Uglovi skretanja i nagiba

Smer kamere se zadaje **Ojlerovim uglovima**:

- **pitch** (nagib): gledanje gore i dole, rotacija oko x-ose,
- **yaw** (skretanje): gledanje levo i desno, rotacija oko y-ose,
- **roll** (valjanje): naginjanje glave u stranu. Kod obične kamere se ne koristi.

Od yaw i pitch dobija se smer gledanja:

```cpp
glm::vec3 direction;
direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
direction.y = sin(glm::radians(pitch));
direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
cameraFront = glm::normalize(direction);
```

Početni yaw je **-90°**. Tada je smer `(0, 0, -1)`, odnosno kamera gleda niz -z, kao što je uobičajeno.

**Upravljanje mišem:**

```cpp
glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);   // sakrij kursor i zadrži ga u prozoru
glfwSetCursorPosCallback(window, mouseMoveCallback);
```

U callback-u se računa koliko se miš pomerio od prošlog poziva:

```cpp
void mouseMoveCallback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }

    float xoffset = (float)(xpos - lastX);
    float yoffset = (float)(lastY - ypos);   // obrnuto, jer y ekrana raste nadole
    lastX = xpos;
    lastY = ypos;

    yaw   += xoffset * 0.1f;                 // 0.1 je osetljivost
    pitch += yoffset * 0.1f;
    if (pitch >  89.0f) pitch =  89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
}
```

- `firstMouse` sprečava skok pri prvom pomeranju, jer je tada `lastX` još proizvoljan broj.
- **Pitch je ograničen na ±89°.** Na 90° smer gledanja postaje paralelan sa „gore“, vektorski proizvod je nula i `lookAt` ne radi, pa bi se slika prevrnula.

### Zum

Zum je promena **fov** ugla u perspektivnoj projekciji: manji ugao daje uvećan prikaz. Najčešće se vezuje za točkić miša:

```cpp
void scrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    fov -= (float)yoffset;
    if (fov < 1.0f)  fov = 1.0f;
    if (fov > 45.0f) fov = 45.0f;
}

// u petlji
glm::mat4 projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
```

Kod orbitalne kamere zum može da bude i promena poluprečnika, odnosno kamera se stvarno približi objektu.

## Osvetljenje

Svetlost u stvarnom svetu je previše složena da bi se računala tačno. Zato se koristi pojednostavljeni model, koji izgleda dovoljno uverljivo, a računa se za svaki piksel.

### Boje

Boja objekta je **ona svetlost koju objekat odbija**. Crven objekat upija sve osim crvene. Zato se boja osvetljenog objekta dobija množenjem boje svetla i boje objekta, komponentu po komponentu:

```
bela svetlost  (1, 1, 1)  ×  objekat (1, 0.5, 0.31)  =  (1, 0.5, 0.31)    objekat izgleda kao što jeste
zelena svetlost (0, 1, 0) ×  objekat (1, 0.5, 0.31)  =  (0, 0.5, 0)       ostaje samo zeleni deo
```

Sam izvor svetlosti (npr. sijalica u vitrini) obično se crta posebnim, jednostavnim šejderom koji uvek daje belu boju, da ne bi i on bio osvetljen.

### Normale

**Normala** je jedinični vektor normalan na površinu, odnosno pokazuje kuda je površina okrenuta. Bez normale se ne zna pod kojim uglom svetlo pada na površinu.

Normala se zadaje kao **još jedan atribut temena**, pored pozicije i koordinate teksture:

```cpp
// pozicija (3)      normala (3)          tekstura (2)
-0.5f, -0.5f, 0.5f,  0.0f, 0.0f, 1.0f,    0.0f, 0.0f,
```

Stride je tada 8 floatova, a normala je atribut 1 sa offsetom 3 (vidi [Stride i offset](../../2D/docs/learnopengl_1.md#stride-i-offset)).

**Kod kocke se temena više ne mogu deliti između strana.** Ugao kocke pripada trima stranama, a svaka od njih ima drugu normalu. Zato svaka strana mora da ima svoja temena. Kocka se onda može zadati na tri načina:

| Način | Temena | Crtanje |
|---|---|---|
| svaki trougao posebno | 36 | `glDrawArrays(GL_TRIANGLES, 0, 36)` |
| 4 temena po strani + EBO | 24 | `glDrawElements(GL_TRIANGLES, 36, ...)` |
| 4 temena po strani, svaka strana kao lepeza | 24 | `for (i = 0; i < 6; i++) glDrawArrays(GL_TRIANGLE_FAN, i * 4, 4)` |

Kod lepeze (`GL_TRIANGLE_FAN`, vidi [Primitivi](../../2D/docs/learnopengl_1.md#primitivi)) četiri temena jedne strane čine dva trougla 0-1-2 i 0-2-3. I ovde temena svake strane moraju da idu CCW gledano spolja.

Redosled atributa u temenu je proizvoljan, npr. pozicija, koordinata teksture, pa normala. Bitno je samo da se `glVertexAttribPointer` i `layout (location = ...)` poklapaju.

Normala se iz vertex šejdera šalje u fragment šejder, a usput se interpolira. Posle interpolacije više nije tačno dužine 1, pa se u fragment šejderu ponovo normalizuje.

### Phong model

**Phong model osvetljenja** sabira tri komponente:

```
┌──────────────┐   ┌──────────────┐   ┌──────────────┐
│   ambient    │ + │   diffuse    │ + │   specular   │ = konačna boja
│ uvek malo    │   │ jače gde     │   │ sjajna tačka │
│ svetla       │   │ površina     │   │ gde se svetlo│
│              │   │ gleda svetlo │   │ odbija u oko │
└──────────────┘   └──────────────┘   └──────────────┘
```

- **Ambient** (ambijentalno): u stvarnosti svetlost se odbija od svega i nikad nije potpuno mrak. To se predstavlja kao mala stalna količina svetla.
- **Diffuse** (difuzno): površina okrenuta ka svetlu je svetlija, a okrenuta bočno tamnija. Ovo daje najviše utiska trodimenzionalnosti.
- **Specular** (spekularno, odsjaj): svetla tačka na sjajnim površinama, tamo gde se svetlo odbija tačno ka posmatraču.

Vertex šejder šalje fragment šejderu poziciju fragmenta **u svetu** i normalu:

```glsl
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

out vec3 FragPos;
out vec3 Normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = normalMatrix * aNormal;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
```

Fragment šejder računa sve tri komponente:

```glsl
#version 330 core
in vec3 FragPos;
in vec3 Normal;

out vec4 FragColor;

uniform vec3 lightPos;
uniform vec3 viewPos;
uniform vec3 lightColor;
uniform vec3 objectColor;

void main()
{
    // ambient
    float ambientStrength = 0.1;
    vec3 ambient = ambientStrength * lightColor;

    // diffuse
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;

    // specular
    float specularStrength = 0.5;
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
    vec3 specular = specularStrength * spec * lightColor;

    vec3 result = (ambient + diffuse + specular) * objectColor;
    FragColor = vec4(result, 1.0);
}
```

Red po red:
- `lightDir = normalize(lightPos - FragPos)`: smer od površine ka svetlu (razlika dve tačke, normalizovana).
- `dot(norm, lightDir)`: kosinus ugla između normale i smera ka svetlu. Kad svetlo pada pravo na površinu, ugao je 0° i rezultat je 1, a kad pada bočno, rezultat je blizu 0.
- `max(..., 0.0)`: kad je svetlo iza površine, kosinus je negativan. Negativno svetlo ne postoji, pa se odseca na 0.
- `reflect(-lightDir, norm)`: smer u kom se svetlo odbija od površine. `-lightDir` je smer od svetla ka površini, jer `reflect` očekuje dolazni smer.
- `dot(viewDir, reflectDir)`: koliko odbijeno svetlo ide ka posmatraču.
- `pow(..., 32)`: **sjajnost** (shininess). Veći broj daje manju i oštriju sjajnu tačku, kao na metalu, a manji veliku i mekanu, kao na plastici.
- `viewPos` je pozicija kamere u svetu i šalje se iz C++-a, svaki frame.

> [!NOTE]
> **Phong preko koeficijenata**
>
> Jačine komponenti se često zadaju kao **koeficijenti**: `kA` (ambijentalni), `kD` (difuzni) i `kS` (spekularni), a sjajnost kao `shine`. Formula je ista, samo se svaka komponenta množi svojim koeficijentom:
>
> ```glsl
> vec3 resA = kA * objectColor;
> vec3 resD = light.kD * (diff * objectColor);
> vec3 resS = light.kS * (spec * material.kS);
> FragColor = vec4(resA + resD + resS, 1.0);
> ```

Svi vektori moraju biti u **istom koordinatnom sistemu**, ovde u svetu. Zato se `FragPos` množi samo model matricom, a `lightPos` i `viewPos` su takođe u svetu.

> [!NOTE]
> **Gouraud i Phong senčenje**
>
> Osvetljenje može da se računa u vertex šejderu, samo za temena, pa da se boja interpolira (Gouraud senčenje). To je brže, ali sjajna tačka izgleda grubo, jer se računa samo u uglovima. Ovde se osvetljenje računa u fragment šejderu, za svaki piksel (Phong senčenje), pa izgleda glatko.

### Normalna matrica

Normale ne smeju da se množe celom model matricom, iz dva razloga:

1. **Translacija** ne sme da utiče na normalu, jer je normala pravac, a ne tačka. To se rešava uzimanjem samo gornjeg levog 3×3 dela matrice (`mat3(model)`), bez translacije.
2. **Neuniformno skaliranje iskrivljuje normale.** Kad se kocka razvuče po x-osi, kosa površina postaje položenija, a normala pomnožena istom matricom nagne se pogrešno i više nije normalna na površinu.

Ispravna matrica za normale je **transponovana inverzna** gornjeg 3×3 dela model matrice:

```cpp
glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(model)));
shader.setMat3("normalMatrix", normalMatrix);
```

Normalna matrica može da se računa i **direktno u vertex šejderu**:

```glsl
Normal = mat3(transpose(inverse(model))) * aNormal;
```

To je kraće i radi isto. Jedina razlika je brzina: inverz je skupa operacija, a u šejderu se računa za svako teme, iako je za ceo objekat ista. Zato je bolje izračunati je jednom po objektu u C++-u i poslati kao uniformu. Za projekat ove veličine radi i jedno i drugo.

Ako bi se svi objekti skalirali uniformno, moglo bi i bez normalne matrice. Ali delovi mašine nastaju **neuniformnim** skaliranjem kocke, pa je normalna matrica obavezna.

### Materijali

Različiti materijali različito reaguju na svetlo: metal ima jak i oštar odsjaj, plastika slab i širok. Zato se boje i sjajnost objekta grupišu u **materijal**:

```glsl
struct Material {
    vec3 ambient;     // boja u senci
    vec3 diffuse;     // osnovna boja
    vec3 specular;    // boja odsjaja
    float shininess;  // sjajnost
};
uniform Material material;
```

I svetlo dobija posebne jačine za svaku komponentu. Ambijentalna je obično mala, a difuzna srednja:

```glsl
struct Light {
    vec3 position;
    vec3 ambient;     // npr. (0.2, 0.2, 0.2)
    vec3 diffuse;     // npr. (0.5, 0.5, 0.5)
    vec3 specular;    // npr. (1.0, 1.0, 1.0)
};
uniform Light light;
```

Proračun je isti kao u Phong modelu, samo se svaka komponenta množi odgovarajućom vrednošću iz materijala i svetla:

```glsl
vec3 ambient  = light.ambient  * material.ambient;
vec3 diffuse  = light.diffuse  * (diff * material.diffuse);
vec3 specular = light.specular * (spec * material.specular);
```

Polja strukture se iz C++-a postavljaju po punom imenu:

```cpp
shader.setVec3("material.diffuse", 0.6f, 0.6f, 0.65f);
shader.setFloat("material.shininess", 64.0f);
```

### Mape osvetljenja

Materijal sa jednom bojom važi za ceo objekat. Kad različiti delovi površine treba da imaju različitu boju ili sjaj (npr. metalni okvir i nalepnica na istom panelu), boje se uzimaju iz tekstura:

- **difuzna mapa**: tekstura umesto `material.diffuse`. Ista boja se koristi i za ambient,
- **spekularna mapa**: crno-bela tekstura koja kaže gde je površina sjajna (belo) a gde mat (crno).

```glsl
struct Material {
    sampler2D diffuse;
    sampler2D specular;
    float shininess;
};

vec3 ambient  = light.ambient  * texture(material.diffuse, TexCoords).rgb;
vec3 diffuse  = light.diffuse  * diff * texture(material.diffuse, TexCoords).rgb;
vec3 specular = light.specular * spec * texture(material.specular, TexCoords).rgb;
```

Dve teksture u istom šejderu čitaju se iz **dve teksturne jedinice**: difuzna iz jedinice 0, spekularna iz jedinice 1 (vidi [Sampler i teksturne jedinice](../../2D/docs/learnopengl_1.md#sampler-i-teksturne-jedinice)):

```cpp
shader.setInt("material.diffuse", 0);
shader.setInt("material.specular", 1);

glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, diffuseMap);
glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, specularMap);
```

### Vrste izvora svetlosti

Do sada je svetlo bilo tačka koja svetli podjednako na sve strane. Postoje tri osnovne vrste izvora svetlosti.

**Usmereno svetlo** (directional light) je toliko daleko da su svi zraci paralelni, kao sunce. Ima samo smer, nema poziciju, i ne slabi sa udaljenošću:

```glsl
vec3 lightDir = normalize(-light.direction);   // smer ka svetlu je suprotan smeru zraka
```

**Tačkasto svetlo** (point light) ima poziciju, svetli na sve strane i **slabi sa udaljenošću**, kao sijalica. Slabljenje (attenuation) se računa ovako:

```
                      1.0
F = ─────────────────────────────────────
     Kc  +  Kl · d  +  Kq · d²
```

gde je d udaljenost fragmenta od svetla, Kc konstantni član (uvek 1.0, da imenilac ne bude manji od 1), Kl linearni, a Kq kvadratni. Na maloj udaljenosti preovlađuje linearni član, a na većoj kvadratni, pa svetlo prvo slabi postepeno, a onda naglo. Vrednosti za željeni domet (sa LearnOpenGL-a):

| Domet | Kc | Kl | Kq |
|---|---|---|---|
| 7 | 1.0 | 0.7 | 1.8 |
| 13 | 1.0 | 0.35 | 0.44 |
| 20 | 1.0 | 0.22 | 0.20 |
| 32 | 1.0 | 0.14 | 0.07 |
| 50 | 1.0 | 0.09 | 0.032 |
| 100 | 1.0 | 0.045 | 0.0075 |

```glsl
float distance    = length(light.position - FragPos);
float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
ambient  *= attenuation;
diffuse  *= attenuation;
specular *= attenuation;
```

**Reflektor** (spotlight) ima poziciju i smer i osvetljava samo unutar kupe, kao baterijska lampa. Kupa je zadata **uglom preseka** (cutOff). Za svaki fragment računa se ugao između smera ka fragmentu i smera reflektora i proverava da li je unutar kupe:

```glsl
float theta = dot(lightDir, normalize(-light.direction));
if (theta > light.cutOff) { /* unutar kupe: računaj osvetljenje */ }
```

Porede se **kosinusi**, a ne uglovi, jer `dot` daje kosinus. Zato se iz C++-a šalje `glm::cos(glm::radians(12.5f))`. Kosinus je veći što je ugao manji, pa uslov „ugao manji od preseka“ postaje `theta > cutOff`.

Oštra ivica kupe izgleda veštački, pa se ivica omekšava drugim, većim uglom (`outerCutOff`, npr. 17.5°). Između dva ugla intenzitet postepeno pada od 1 do 0:

```glsl
float epsilon   = light.cutOff - light.outerCutOff;
float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
diffuse  *= intensity;
specular *= intensity;
```

**Više svetala** se dobija sabiranjem doprinosa svakog svetla. Svaka vrsta svetla dobija svoju funkciju u šejderu, a tačkasta svetla se drže u nizu:

```glsl
#define NR_POINT_LIGHTS 2
uniform PointLight pointLights[NR_POINT_LIGHTS];

vec3 result = CalcDirLight(dirLight, norm, viewDir);
for (int i = 0; i < NR_POINT_LIGHTS; i++)
    result += CalcPointLight(pointLights[i], norm, FragPos, viewDir);
```

Element niza se iz C++-a postavlja po imenu sa indeksom, npr. `"pointLights[0].position"`.

## Modeli

Jednostavna tela (kocka, kutija) lako se zadaju u kodu. Složeni oblici, kao bočica parfema, prave se u programima za modelovanje (Blender i slični) ili se preuzimaju gotovi, pa se učitavaju iz fajla.

### Format OBJ i MTL

**OBJ** je tekstualni format: svaki red počinje oznakom šta opisuje.

```
mtllib bottle.mtl          # fajl sa materijalima
v  0.0 1.0 0.0             # pozicija temena
vt 0.5 1.0                 # koordinata teksture
vn 0.0 1.0 0.0             # normala
usemtl Glass               # materijal za stranice ispod
f 1/1/1 2/2/2 3/3/3        # stranica: pozicija/tekstura/normala za svako teme
```

Brojevi u `f` redovima su **redni brojevi** ranije navedenih `v`, `vt` i `vn` redova (počinju od 1), isto kao indeksi u EBO-u.

**MTL** fajl opisuje materijale, sa istim pojmovima kao u [Materijali](#materijali):

```
newmtl Glass
Ka 0.1 0.1 0.1             # ambient
Kd 0.8 0.8 0.9             # diffuse
Ks 1.0 1.0 1.0             # specular
Ns 96.0                    # shininess
map_Kd glass.png           # difuzna tekstura
```

Putanje u `.obj` i `.mtl` fajlovima (`mtllib`, `map_Kd`) treba da budu **relativne**, u odnosu na folder modela. Inače program traži fajlove na putanji sa računara na kom je model napravljen.

### Assimp

**Assimp** (Open Asset Import Library) učitava modele iz desetina formata i pretvara ih u **jednu zajedničku strukturu**, pa program ne mora da zna detalje svakog formata:

```
aiScene
├── mRootNode          ← koren stabla čvorova
│     ├── mMeshes[]    ← indeksi mesh-eva ovog čvora
│     └── mChildren[]  ← podčvorovi
├── mMeshes[]          ← svi mesh-evi scene
│     └── aiMesh
│           ├── mVertices[]         pozicije
│           ├── mNormals[]          normale
│           ├── mTextureCoords[0][] koordinate teksture
│           ├── mFaces[]            stranice, odnosno indeksi
│           └── mMaterialIndex      koji materijal koristi
└── mMaterials[]       ← svi materijali
```

- **Mesh** je jedan deo modela sa jednim materijalom, npr. staklo bočice i čep su dva mesh-a.
- **Čvorovi** čine stablo: svaki čvor sadrži indekse mesh-eva i podčvorove. Tako model zna da čep „pripada“ bočici.

Učitavanje:

```cpp
Assimp::Importer importer;
const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs);

if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
{
    std::cout << "ERROR::ASSIMP::" << importer.GetErrorString() << std::endl;
    return;
}
```

- `aiProcess_Triangulate`: stranice sa više od tri temena deli na trouglove, jer GPU crta samo trouglove (vidi [Primitivi](../../2D/docs/learnopengl_1.md#primitivi)).
- `aiProcess_FlipUVs`: okreće v-koordinatu teksture, iz istog razloga zbog kog se slike okreću pri učitavanju (vidi [Okretanje slike](../../2D/docs/learnopengl_1.md#okretanje-slike)).
- `aiProcess_GenNormals`: pravi normale ako ih model nema.
- `aiProcess_GenSmoothNormals`: kao prethodna, ali pravi glatke normale (prosek normala susednih stranica, vidi [Valjak i normale](#valjak-i-normale)).
- `aiProcess_CalcTangentSpace`: računa tangente, koje su potrebne tek za normal mape.

### Mesh i Model

Assimp-ova struktura se prevodi u dve klase.

**Mesh** sadrži temena, indekse i teksture jednog dela modela i ima svoj VAO, VBO i EBO, isto kao kvadrat u 2D projektu:

```cpp
struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

// u setupMesh: stride je sizeof(Vertex), a offset svakog polja daje offsetof
glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
```

Članovi strukture u memoriji stoje jedan za drugim, pa je niz struktura `Vertex` isti onakav niz brojeva kakav je bio `vertices[]` u 2D projektu. `offsetof` računa offset umesto da se piše ručno `3 * sizeof(float)`.

**Model** učitava fajl preko Assimp-a i rekurzivno prolazi kroz stablo čvorova:

```cpp
void processNode(aiNode* node, const aiScene* scene)
{
    for (unsigned int i = 0; i < node->mNumMeshes; i++)
        meshes.push_back(processMesh(scene->mMeshes[node->mMeshes[i]], scene));
    for (unsigned int i = 0; i < node->mNumChildren; i++)
        processNode(node->mChildren[i], scene);
}
```

- `processMesh` prepisuje pozicije, normale, koordinate tekstura i indekse iz `aiMesh` u `Mesh`, i učitava teksture iz materijala.
- Ista tekstura se ne učitava dvaput: model pamti već učitane teksture (`textures_loaded`) i ponovo koristi njihov id.
- `Model::Draw` samo pozove `Draw` za svaki mesh.

Teksture se šejderu daju po dogovorenim imenima, pa `Mesh::Draw` zna koju teksturu u koju jedinicu da veže. Na primer `texture_diffuse1`, `texture_specular1` i tako dalje, a u šejderu mora da postoji uniforma baš tog imena:

```glsl
uniform sampler2D texture_diffuse1;
FragColor = texture(texture_diffuse1, TexCoords) * vec4(ambient + diffuse + specular, 1.0);
```

> [!NOTE]
> **Okretanje teksture modela**
>
> `aiProcess_FlipUVs` okreće koordinate teksture, a `stbi_set_flip_vertically_on_load(true)` okreće samu sliku. Oba rešavaju isti problem, pa ako su oba uključena, tekstura se okrene dvaput i bude naopako. Pošto je `stbi_set_flip_vertically_on_load` jedan prekidač za celu biblioteku (vidi [Okretanje slike](../../2D/docs/learnopengl_1.md#okretanje-slike)), pre učitavanja tekstura modela treba proveriti u kom je položaju.

**Jedan model, više objekata:** model se učita jednom, a crta se više puta sa različitom model matricom i bojom, isto kao što je u 2D projektu jedan kvadrat crtao sve. Pet bočica u vitrini je jedan model nacrtan pet puta.

## Providnost u 3D

Blending radi isto kao u 2D (vidi [Providnost (blending)](../../2D/docs/learnopengl_1.md#providnost-blending)), ali u 3D se sudara sa testom dubine.

### Redosled crtanja

**Problem:** providan objekat, npr. staklo vitrine, pri crtanju upiše svoju dubinu u dubinski bafer. Ako se posle njega crta objekat koji je iza stakla (bočica), test dubine kaže da je bočica iza nečega i odbaci je, pa se kroz staklo vidi pozadina umesto bočice. Test dubine ne zna da je ono ispred providno.

**Rešenje je redosled crtanja:**

1. Prvo se crtaju svi **neprovidni** objekti, bilo kojim redom. Test dubine ih sam sredi.
2. Zatim se crtaju **providni** objekti, **sortirani od najdaljeg do najbližeg** kameri, da bi se svaki pomešao sa onim što je već iza njega.

```cpp
// sortiranje providnih objekata po udaljenosti od kamere, od najdaljeg ka najbližem
std::sort(transparent.begin(), transparent.end(), [&](const glm::vec3& a, const glm::vec3& b) {
    return glm::length(cameraPos - a) > glm::length(cameraPos - b);
});
```

- Kad je providan objekat samo jedan (staklo), nema šta da se sortira: dovoljno je da se crta poslednji.
- Za vreme crtanja providnih objekata često se uključi `glDepthMask(GL_FALSE)`. Oni se tada i dalje testiraju prema neprovidnim objektima, ali jedni druge ne blokiraju. Posle toga se vraća `glDepthMask(GL_TRUE)`.
- Potpuno providni delovi teksture mogu i da se odbace sa `discard`, kao u 2D projektu. Tada ne upisuju ni dubinu.

### Bilbordi

**Bilbord** je kvadrat koji je uvek okrenut ka kameri. Koristi se za efekte koji nemaju pravi 3D oblik: dim, iskre, oblak spreja. Sa slikom oblaka na bilbordu, odakle god da se gleda, vidi se oblak, a ne tanka ivica kvadrata.

Kvadrat se okreće ka kameri tako što se njegova temena ne pomeraju po x i y osi sveta, nego po osama **kamere**, „desno“ i „gore“. Te dve ose mogu da se pročitaju direktno iz view matrice, jer su njeni prvi redovi upravo ose kamere izražene u svetu:

```cpp
glm::vec3 camRight(view[0][0], view[1][0], view[2][0]);
glm::vec3 camUp   (view[0][1], view[1][1], view[2][1]);
```

GLM matricu indeksira kao `[kolona][red]`, pa `view[0][0], view[1][0], view[2][0]` čitaju prvi red.

U vertex šejderu se od centra bilborda, veličine i ugla kvadrata (aPos od -0.5 do 0.5, kao u 2D) dobija pozicija temena:

```glsl
uniform vec3 center;
uniform float size;
uniform vec3 camRight;
uniform vec3 camUp;

void main()
{
    vec3 worldPos = center + camRight * aPos.x * size + camUp * aPos.y * size;
    gl_Position = projection * view * vec4(worldPos, 1.0);
}
```

Model matrica ovde nije potrebna, jer se pozicija računa direktno u svetu. Bilbordi su providni, pa za njih važi sve iz [Redosled crtanja](#redosled-crtanja): crtaju se posle neprovidnih objekata, sortirani od najdaljeg ka najbližem.

## Dodatne tehnike

Tri tehnike koje se često koriste uz osnove: tela sa zaobljenim površinama, provera da li pogled pogađa objekat i provera da li se dva objekta dodiruju.

### Valjak i normale

Valjak se u kodu pravi kao **prizma sa mnogo strana**. Krug se podeli na N delova (npr. 32), a tačke na krugu poluprečnika r su:

```cpp
for (int i = 0; i <= N; i++)
{
    float a = 2.0f * glm::pi<float>() * i / N;
    glm::vec3 p(r * cos(a), y, r * sin(a));
}
```

- **Omotač** čini N pravougaonika (po dva trougla) između donjeg i gornjeg kruga.
- **Osnove** su krugovi, svaki kao lepeza trouglova (`GL_TRIANGLE_FAN`) oko centra.
- Temena na ivici osnove se **ne dele** sa omotačem, jer osnova ima normalu `(0, ±1, 0)`, a omotač bočnu, isto kao kod kocke.
- Redosled temena mora biti CCW gledano spolja, za omotač i za obe osnove. Donja osnova se gleda odozdo, pa ide suprotnim redom od gornje.

Za normale omotača postoje dve mogućnosti:

| Normale | Kako se računaju | Izgled |
|---|---|---|
| **po ravnima** (ravno senčenje) | svaki pravougaonik ima jednu normalu, ka sredini njegovog ugla | vide se ivice, kao prizma |
| **uprosečene** (glatko senčenje) | svako teme ima normalu `(cos a, 0, sin a)`, prosek normala dve susedne ravni | valjak izgleda okruglo |

Kod uprosečenih normala interpolacija između temena (vidi [Interpolacija](../../2D/docs/learnopengl_1.md#interpolacija)) daje glatku promenu osvetljenja preko cele površine, iako je ona zapravo sastavljena od ravnih delova.

### Pogađanje objekta pogledom

Zadatak: kad se klikne mišem, proveriti da li kamera gleda u objekat, odnosno da li nišan na sredini ekrana „pogađa“ kocku. Pogled je **zrak**: počinje u kameri (`cameraPos`) i ide u smeru gledanja (`at`).

Najlakše je proveru raditi u **lokalnom prostoru objekta**, gde je kocka jednostavna kutija od -0.5 do 0.5 po svim osama, bez obzira na to kako je okrenuta i pomerena u svetu. Zrak se prebaci u taj prostor **inverznom model matricom**:

```cpp
glm::mat4 inv = glm::inverse(model);
glm::vec3 o = glm::vec3(inv * glm::vec4(cameraPos, 1.0f));   // tačka: w = 1
glm::vec3 d = glm::vec3(inv * glm::vec4(at, 0.0f));          // smer:  w = 0
```

Ovde se vidi zašto je bitna [homogena koordinata](#homogene-koordinate): početak zraka je tačka i na njega deluje translacija, a smer nije.

Onda se proveri da li zrak seče kutiju. Za svaku osu izračuna se na kojoj udaljenosti t zrak ulazi i izlazi iz „sloja“ između dve strane kutije, pa zrak pogađa kutiju ako se ta tri intervala preklapaju:

```cpp
bool rayHitsBox(glm::vec3 o, glm::vec3 d, glm::vec3 boxMin, glm::vec3 boxMax)
{
    float tNear = -1e9f, tFar = 1e9f;
    for (int i = 0; i < 3; i++)
    {
        if (fabs(d[i]) < 1e-6f)                                  // zrak paralelan sa stranama
        {
            if (o[i] < boxMin[i] || o[i] > boxMax[i]) return false;
            continue;
        }
        float t1 = (boxMin[i] - o[i]) / d[i];
        float t2 = (boxMax[i] - o[i]) / d[i];
        if (t1 > t2) std::swap(t1, t2);
        tNear = std::max(tNear, t1);
        tFar  = std::min(tFar, t2);
        if (tNear > tFar) return false;                          // intervali se ne preklapaju
    }
    return tFar >= 0.0f;                                         // kutija nije iza kamere
}
```

Na ovaj način bi se, na primer, dugme na mašini moglo pritisnuti klikom kad se nišan nalazi na njemu.

### Kolizija

Zadatak: proveriti da li se dva objekta dodiruju. Tačna provera za složene oblike je teška, pa se svako telo uprosti **kutijom koja ga obuhvata** (box collider, AABB, axis-aligned bounding box): najmanjom kutijom sa stranama paralelnim osama sveta u koju telo staje. Kutija se pamti sa dva ugla, `min` i `max`.

- Za kocku centra c i polovine stranice h: `min = c - h`, `max = c + h`.
- Za uspravan valjak poluprečnika r i visine v: `min = c - (r, v/2, r)`, `max = c + (r, v/2, r)`.

Dve kutije se seku ako se preklapaju **po sve tri ose**:

```cpp
bool boxesOverlap(glm::vec3 aMin, glm::vec3 aMax, glm::vec3 bMin, glm::vec3 bMax)
{
    return aMin.x <= bMax.x && aMax.x >= bMin.x &&
           aMin.y <= bMax.y && aMax.y >= bMin.y &&
           aMin.z <= bMax.z && aMax.z >= bMin.z;
}
```

Dovoljno je da po jednoj osi nema preklapanja, pa da između tela postoji razmak. Ako je telo zarotirano, kutija se računa od njegovih uglova posle model matrice (najmanji i najveći x, y i z), pa je malo veća od tela.

## Natpis preko 3D scene

Poluprovidan natpis sa imenom i indeksom mora uvek da bude preko scene, u uglu ekrana, bez obzira na kameru. To je 2D element u 3D programu, pa se crta **poslednji**, posebnim podešavanjima:

1. **Isključi se test dubine**, da natpis ne bi bio sakriven iza nekog objekta.
2. **Koristi se ortografska projekcija u pikselima**, bez kamere: `glm::ortho(0, širina, 0, visina)`. Tada je natpis uvek na istom mestu na ekranu i iste veličine, isto kao u 2D projektu. Može da se iskoristi i šejder iz 2D projekta, koji piksele sam pretvara u NDC.
3. **Blending ostaje uključen**, a providnost natpisa (npr. 0.75) dolazi iz uniforme, kao u 2D.
4. Kvadrat natpisa mora biti zadat **CCW**, da ga culling ne bi odbacio. Kvadrat iz 2D projekta to već jeste.
5. Posle crtanja test dubine se vraća u stanje koje je korisnik izabrao tasterom, a ne uvek na „uključeno“.

Isto se crta i **nišan** (crosshair) na sredini ekrana: 2D tekstura „zaključana“ za ekran, na koju matrice kamere ne utiču.

```cpp
// posle cele 3D scene
glDisable(GL_DEPTH_TEST);
overlayShader.Activate();
overlayShader.setMat4("projection", glm::ortho(0.0f, (float)screenW, 0.0f, (float)screenH));
drawNameLabel();
if (depthTest) glEnable(GL_DEPTH_TEST);
```

Na kraju, kao i u 2D, svi objekti (VAO, VBO, EBO, teksture, šejderi) brišu se pre uništavanja prozora (vidi [Brisanje resursa](../../2D/docs/learnopengl_1.md#brisanje-resursa)).