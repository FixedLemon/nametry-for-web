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

- 音色は近似です。SoundIL の標準音色の定義が手元にないため、`@1` 矩形波、`@2` 三角波、`@3` 25%パルス、`@8` のこぎり波などを当てています。`@B` は無視します。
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
