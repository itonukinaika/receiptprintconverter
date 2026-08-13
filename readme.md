# 医師協Zebra for Karteでレシートプリンタを使用するためのフィルタ receiptprintconverter
- NTT東日本Future Clinic 21、NTT東日本Future Clinic Warpを、これまで20年以上使用していたが、Future Clinicのサービスが打ち切りになり、乗り換えが必要になった。
- Future Clinicは、レシートプリンタへの出力がサポートされていて、院内のシステムはレシートプリンタを前提に構築されていた。
- レシートプリンタは印字が高速で、用紙が小さくて邪魔にならないのため、大変利便性が高い。飲食店の厨房でも、よく利用されているのはこのため。
- 医師協Zebra for Karteは、指示箋の印刷がA4用紙に決め打ちされて印字される仕様であり、用紙周辺の余白や枠線があるため、そのままではレシートプリンタで印字できない。ドライバで単純に縮小すると、字が小さすぎて読めない。
- 新たにA4プリンタを置く場所が無い。既存のレシートプリンタ（当院ではTSP800II）がもったいない。
- そこで、MS Publisher Color Printerドライバ（Windows標準）で仮想プリンタを作成、 https://github.com/lomo74/mfilemon で仮想ポートを作ってPostScriptを書き出し、 https://www.ghostscript.com/ でレンダリングして、周囲の枠線を切り取った上で、全体を縮小してレシートプリンタで印字するツール作成した。今回はZoo CodeとGemma4 31B（ローカル）を組み合わせる体験を兼ねたが、十分に実用的であった。
# 使い方
- 医師協Zebra for Karteのサーバーではなく、クライアント側にインストールしてください（おそらくサーバー側でも動作しますが、許可なくサーバーの設定を変更するのは、よくありません）
- 仮想プリンタや仮想ポートの作成とGhostscriptのインストールは、AIに質問して各自行ってください
- mfilemonの設定例（本ツールをC:\ReceiptPrintConverterにインストールした場合）
```
Output path
C:\ReceiptPrintConverter
Filename pattern
job%i.ps
User command (%f = filename, %p = path)
C:\ReceiptPrintConverter\receiptprintconverter.exe %f
```
- receiptprintconverter.iniを編集してGhostscriptのパスや、TSP800IIのプリンタ名を設定してください。
- エラーはerrorlog.txtに出力されます

