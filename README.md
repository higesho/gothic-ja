# ゴシック シリーズ 日本語化プロジェクト

ゴシック（Gothic）シリーズを日本語で遊べるようにする、非公式のファンメイド日本語化プロジェクトです。
Steam で販売されている版を対象にしています。
開発元・販売元とは関係ありません。

- サイト（作品の紹介・入れ方）: https://higesho.github.io/gothic-ja/
- ダウンロード: [リリース](https://github.com/higesho/gothic-ja/releases)

## 作品一覧

| 作品 | 状態 | ダウンロード |
|---|---|---|
| ゴシック（Gothic） | 公開中 | [Gothic_JP.zip](https://github.com/higesho/gothic-ja/releases/tag/gothic1-v1.2) |
| ゴシック II（Gothic II: Gold Edition） | 公開中 | [Gothic2_JP.zip](https://github.com/higesho/gothic-ja/releases/tag/gothic2-v1.2) |
| ゴシック 3（Gothic 3） | 公開中 | [Gothic3_JP.zip](https://github.com/higesho/gothic-ja/releases/tag/gothic3-v1.1) |
| ゴシック 3 フォーセイクン・ゴッズ（Gothic 3: Forsaken Gods Enhanced Edition） | 公開中 | [Gothic3FG_JP.zip](https://github.com/higesho/gothic-ja/releases/tag/gothic3fg-v1.0) |
| アルカニア（ArcaniA – Gothic 4） | 公開中 | [ArcaniA_JP.zip](https://github.com/higesho/gothic-ja/releases/tag/arcania-v1.0) |

入れ方と外し方は、サイトの各作品のページをご覧ください。
どのパッチも、ゲームのファイルを書き換えません。配布物には原作のプログラムやデータは入っていません。

## ソース

`src/gothic1/`（ゴシック）、`src/gothic2/`（ゴシック II）、`src/gothic3/`（ゴシック 3）、`src/gothic3fg/`（ゴシック 3 フォーセイクン・ゴッズ）、`src/arcania/`（アルカニア）は、日本語化 DLL のソースです（ゴシックとゴシック II は `wsock32.dll`、ほかは `winmm.dll`）。Visual Studio 2022 の `build.bat` でビルドします。

DLL は exe の中の位置を固定値で持たず、起動時に `sigs.h` のパターンで探します。`sigs.h` は `mksig.py`（Python と pefile が必要）が Steam 版の `GothicMod.exe`（ゴシック II は `Gothic2.exe`）から作ります。

ゴシック 3 とフォーセイクン・ゴッズの DLL は、ゲームの DLL が公開している関数を名前で探すので、`sigs.h` は使いません。ビルドには [MinHook](https://github.com/TsudaKageyu/minhook)（BSD ライセンス）を `src/gothic3/minhook/`（フォーセイクン・ゴッズは `src/gothic3fg/minhook/`）に置いてください。

アルカニアの DLL も `sigs.h` は使わず、`patch.c` に書いたパターンで必要な場所を探します。ビルドには MinHook を `src/arcania/minhook/` に置いてください。

## ご意見・誤訳の報告

誤訳や不自然な訳に気づいたら、Issues で教えてください。

## クレジット・権利

- Gothic、Gothic II、Gothic 3、Gothic 3: Forsaken Gods、ArcaniA の権利は THQ Nordic にあります。ゲームの画像・文章の権利は原作の権利者にあります。
- 文字の表示には BIZ UD明朝（Copyright 2022 The BIZ UDMincho Project Authors、SIL Open Font License 1.1）を使っています。アルカニアは BIZ UDPゴシック（Copyright 2022 The BIZ UDGothic Project Authors、同じライセンス）です。
