# なめとらい Web版（Emscripten）

WonderWitch 用「なめとらい」の元のCソース（`../src`）を**書き換えずに**そのまま使い、
WonderWitch の機能を代わりに用意する層をかぶせて WebAssembly にしたものです。

## 遊び方

`dist/index.html` をブラウザで開くだけで動きます（ファイル1つで、サーバーは不要です）。

| WonderSwan | キーボード |
|---|---|
| X ボタン（上下左右） | 矢印キー / WASD |
| A | Z / Space |
| B | X / Backspace |
| START | Enter |

ゲームパッドも使えます。ハイスコアはブラウザの localStorage に保存します。

全画面表示は「全画面で遊ぶ」ボタン、<kbd>F</kbd> キー、または画面のダブルクリックで切り替えます（<kbd>Esc</kbd> で戻ります）。
全画面では縦横比を保ったまま画面いっぱいに拡大し、4倍以上になるときは整数倍にしてドットの大きさを揃えます。

## ビルド

Emscripten（emsdk）が `C:\emsdk` にある前提です（別の場所なら環境変数 `EMSDK` か `-Emsdk` で指定します）。

```powershell
powershell -ExecutionPolicy Bypass -File web\build.ps1
```

## 構成

| パス | 内容 |
|---|---|
| `shim/ww.h` | 全ソースに強制インクルードする互換ヘッダー（`far`、BYTE/WORD、15ビットの `rand` など） |
| `shim/ww_shim.c` | 画面2面・スプライト128個・スプライトウィンドウ・パレットの描画、キー入力、75.47Hzのtick と `sys_wait`、セーブ |
| `shim/il_sound.h`, `resource.h`, `fcntl.h`, `sys/*.h` | WonderWitch / SoundIL のヘッダーの代わり |
| `shell/sound.js` | 元の `.mml` を解釈して鳴らす、4チャンネルの波形メモリ音源とノイズ音源 |
| `shell/shell.html` | ページ本体（キャンバス、キーとパッドの入力） |
| `build.ps1` | `../src` を `build/` にコピーしてからビルド（`il_sound.h` だけ shim 側のものを使う） |

## 元の機種との違い

- 音源はワンダースワンのハードウェア仕様（[WSdev wiki](https://ws.nesdev.org/wiki/Sound)）に合わせて再現しています。32ステップ・4ビットの波形メモリ、11ビットの周波数レジスタによる音程の丸め、4ビットの音量、ノイズ用 LFSR、24kHz 出力、内蔵スピーカー向けの8ビットへの丸めです。曲の進行は 75.47Hz の刻みで処理します（SoundIL の実際の刻みは不明なので推定です）。
- 音色は近似です。SoundIL の標準音色の定義が公開されていないため、`@1` 矩形波、`@2` 三角波、`@3` 25%パルス、`@8` のこぎり波などを当てています。`@B` は無視します。ノイズのタップ設定はモード0（32767ステップ）を仮定しています。
- モノクロのワンダースワンではなく、ワンダースワンカラーとして動きます。
- タイトル画面で START を押して「終了」すると、ページ上に再起動の案内を出します。

## ライセンス

このWeb版は、長 健太（Kenta Cho / ABA Games）さんによる WonderWitch 用ゲーム
[「なめとらい」](https://www.asahi-net.or.jp/~cs8k-cyu/ww/nametry.html) ver. 1.01 のソースコード（`../src`）をもとにしています。
元のソフトウェアは以下の BSD スタイル・ライセンスのもとで配布されています（原文は `../README.txt` にあります）。

```text
Nametry (なめとらい)

License
-------

Copyright 2001 Kenta Cho. All rights reserved.

Redistribution and use in source and binary forms,
with or without modification, are permitted provided that
the following conditions are met:

 1. Redistributions of source code must retain the above copyright notice,
    this list of conditions and the following disclaimer.

 2. Redistributions in binary form must reproduce the above copyright notice,
    this list of conditions and the following disclaimer in the documentation
    and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES,
INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND
FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL
THE REGENTS OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

### 同梱しているオープンソースソフトウェア

`dist/index.html` には、ビルドに使った Emscripten のランタイムと、その C 標準ライブラリ（musl）が組み込まれています。
原文はそれぞれ emsdk の `upstream/emscripten/LICENSE` と `upstream/emscripten/system/lib/libc/musl/COPYRIGHT` にあります。
（コンパイラ補助ルーチンの compiler-rt は Apache 2.0 + LLVM Exception のため、表記は不要です。）

#### Emscripten（MIT License）

```text
Copyright (c) 2010-2014 Emscripten authors, see AUTHORS file.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
```

#### musl libc（MIT License）

```text
musl as a whole is licensed under the following standard MIT license:

----------------------------------------------------------------------
Copyright © 2005-2020 Rich Felker, et al.

Permission is hereby granted, free of charge, to any person obtaining
a copy of this software and associated documentation files (the
"Software"), to deal in the Software without restriction, including
without limitation the rights to use, copy, modify, merge, publish,
distribute, sublicense, and/or sell copies of the Software, and to
permit persons to whom the Software is furnished to do so, subject to
the following conditions:

The above copyright notice and this permission notice shall be
included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
----------------------------------------------------------------------

Authors/contributors include:

A. Wilcox
Ada Worcester
Alex Dowad
Alex Suykov
Alexander Monakov
Andre McCurdy
Andrew Kelley
Anthony G. Basile
Aric Belsito
Arvid Picciani
Bartosz Brachaczek
Benjamin Peterson
Bobby Bingham
Boris Brezillon
Brent Cook
Chris Spiegel
Clément Vasseur
Daniel Micay
Daniel Sabogal
Daurnimator
David Carlier
David Edelsohn
Denys Vlasenko
Dmitry Ivanov
Dmitry V. Levin
Drew DeVault
Emil Renner Berthing
Fangrui Song
Felix Fietkau
Felix Janda
Gianluca Anzolin
Hauke Mehrtens
He X
Hiltjo Posthuma
Isaac Dunham
Jaydeep Patil
Jens Gustedt
Jeremy Huntwork
Jo-Philipp Wich
Joakim Sindholt
John Spencer
Julien Ramseier
Justin Cormack
Kaarle Ritvanen
Khem Raj
Kylie McClain
Leah Neukirchen
Luca Barbato
Luka Perkov
Lynn Ochs
M Farkas-Dyck (Strake)
Mahesh Bodapati
Markus Wichmann
Masanori Ogino
Michael Clark
Michael Forney
Mikhail Kremnyov
Natanael Copa
Nicholas J. Kain
orc
Pascal Cuoq
Patrick Oppenlander
Petr Hosek
Petr Skocik
Pierre Carrier
Reini Urban
Rich Felker
Richard Pennington
Ryan Fairfax
Samuel Holland
Segev Finer
Shiz
sin
Solar Designer
Stefan Kristiansson
Stefan O'Rear
Szabolcs Nagy
Timo Teräs
Trutz Behn
Will Dietz
William Haddon
William Pitcock

Portions of this software are derived from third-party works licensed
under terms compatible with the above MIT license:

The TRE regular expression implementation (src/regex/reg* and
src/regex/tre*) is Copyright © 2001-2008 Ville Laurikari and licensed
under a 2-clause BSD license (license text in the source files). The
included version has been heavily modified by Rich Felker in 2012, in
the interests of size, simplicity, and namespace cleanliness.

Much of the math library code (src/math/* and src/complex/*) is
Copyright © 1993,2004 Sun Microsystems or
Copyright © 2003-2011 David Schultz or
Copyright © 2003-2009 Steven G. Kargl or
Copyright © 2003-2009 Bruce D. Evans or
Copyright © 2008 Stephen L. Moshier or
Copyright © 2017-2018 Arm Limited
and labelled as such in comments in the individual source files. All
have been licensed under extremely permissive terms.

The ARM memcpy code (src/string/arm/memcpy.S) is Copyright © 2008
The Android Open Source Project and is licensed under a two-clause BSD
license. It was taken from Bionic libc, used on Android.

The AArch64 memcpy and memset code (src/string/aarch64/*) are
Copyright © 1999-2019, Arm Limited.

The implementation of DES for crypt (src/crypt/crypt_des.c) is
Copyright © 1994 David Burren. It is licensed under a BSD license.

The implementation of blowfish crypt (src/crypt/crypt_blowfish.c) was
originally written by Solar Designer and placed into the public
domain. The code also comes with a fallback permissive license for use
in jurisdictions that may not recognize the public domain.

The smoothsort implementation (src/stdlib/qsort.c) is Copyright © 2011
Lynn Ochs and is licensed under an MIT-style license.

The x86_64 port was written by Nicholas J. Kain and is licensed under
the standard MIT terms.

The mips and microblaze ports were originally written by Richard
Pennington for use in the ellcc project. The original code was adapted
by Rich Felker for build system and code conventions during upstream
integration. It is licensed under the standard MIT terms.

The mips64 port was contributed by Imagination Technologies and is
licensed under the standard MIT terms.

The powerpc port was also originally written by Richard Pennington,
and later supplemented and integrated by John Spencer. It is licensed
under the standard MIT terms.

All other files which have no copyright comments are original works
produced specifically for use as part of this library, written either
by Rich Felker, the main author of the library, or by one or more
contibutors listed above. Details on authorship of individual files
can be found in the git version control history of the project. The
omission of copyright and license comments in each file is in the
interest of source tree size.

In addition, permission is hereby granted for all public header files
(include/* and arch/*/bits/*) and crt files intended to be linked into
applications (crt/*, ldso/dlstart.c, and arch/*/crt_arch.h) to omit
the copyright notice and permission notice otherwise required by the
license, and to use these files without any requirement of
attribution. These files include substantial contributions from:

Bobby Bingham
John Spencer
Nicholas J. Kain
Rich Felker
Richard Pennington
Stefan Kristiansson
Szabolcs Nagy

all of whom have explicitly granted such permission.

This file previously contained text expressing a belief that most of
the files covered by the above exception were sufficiently trivial not
to be subject to copyright, resulting in confusion over whether it
negated the permissions granted in the license. In the spirit of
permissive licensing, and of not having licensing issues being an
obstacle to adoption, that text has been removed.
```
