### 3D simulacija mašine za parfeme

3D verzija [2D simulacije](../2D) vending mašine za parfeme, izrađena u C++-u i OpenGL-u 3.3 (core profile).

Ovaj fajl opisuje kako je projekat napravljen: strukturu, kako delovi rade zajedno i zašto su implementirani baš tako. Teorija na kojoj se projekat zasniva (vektori i matrice, transformacije, koordinatni sistemi i projekcija, dubinski bafer, odstranjivanje naličja, kamera, osvetljenje, providnost u 3D) nalazi se u [learnopengl_2.md](docs/learnopengl_2.md), a osnove OpenGL-a iz 2D projekta u [learnopengl_1.md](../2D/docs/learnopengl_1.md).

#### Podešavanje i pokretanje

Projekat je prazan C++ projekat (Empty Project) u Visual Studiju, platforma x64. Otvara se preko `PerfumeVendingMachine/PerfumeVendingMachine.slnx`.

Biblioteke su dodate preko NuGet-a:
- **glfw** 3.5.1,
- **glew-2.2.0** 2.2.0.1,
- **glm** 1.0.3, biblioteka za vektore i matrice,
- **Assimp** 3.0.0 i **Assimp.redist** 3.0.0, učitavanje 3D modela iz fajla.

Kao i u 2D projektu, folder `packages/` je deo repozitorijuma, pa se projekat na drugom računaru otvara i pokreće bez interneta i bez dodatnog podešavanja.

U Project → Properties → Linker → Input → Additional Dependencies dodat je `opengl32.lib`, Windowsova OpenGL biblioteka.

Program se pokreće iz Visual Studija (F5). Tada je radni folder folder projekta, pa se šejderi (`scene.vert`, `scene.frag`, `overlay.vert`, `overlay.frag`), model i slike (`res/`) učitavaju relativnim putanjama.

#### Model

Bočica je model [Elegant Glass Perfume Bottle](https://www.cgtrader.com/free-3d-models/various/various-models/elegant-glass-perfume-bottle) sa CGTrader-a (besplatan, Royalty Free). Fajlovi `Bottle_01.obj` i `Bottle_01.mtl` nalaze se jedan pored drugog u `res/`, a `.obj` fajl poziva `.mtl` relativnom putanjom (`mtllib Bottle_01.mtl`). Model nije dodat u projekat u Visual Studiju, jer bi ga linker tada tretirao kao objektni fajl. Pošto `.gitignore` za Visual Studio ignoriše sve `.obj` fajlove, na kraju je dodat izuzetak `!**/res/*.obj`, pa je model deo repozitorijuma.

#### Komande

| Taster | Radnja |
|---|---|
| 1–5 | izbor parfema; posle plaćanja dugme izabranog parfema pokreće prskanje |
| Space | dugme izabranog parfema |
| C | ubacivanje kovanice (50 RSD) |
| K | plaćanje karticom |
| Z | test dubine uključen/isključen |
| X | odstranjivanje naličja uključeno/isključeno |
| miš | kamera kruži oko mašine |
| točkić | zum |
| Esc | izlaz |

![3D](./docs/images/3D.png)