package io.github.p5rrecomp;

import java.util.HashMap;
import java.util.Locale;
import java.util.Map;

/**
 * The launcher's texts in the device's language. Callers keep their Spanish and English pair (t(es, en)); the other
 * languages are looked up here by the English text, which falls back to English when a text has no translation.
 * Texts with a variable part take it through String.format (%s, %d), so the key stays the same.
 * Only the launcher: the game picks its own text language (the "language" key of config.txt, or the device's).
 */
final class Lang {
    // The columns of the table, after the English key.
    private static final Map<String, String> INDONESIAN = new HashMap<>();
    private static String override;
    private static final String[] COLUMNS = {"fr", "de", "it", "pt", "ja", "ko", "zh-Hans", "zh-Hant"};
    private static final Map<String, String[]> TABLE = new HashMap<>();
    private static final String DEVICE = device();

    private Lang() {}

    /** The device's language as one of es, en and the table's columns (anything else: en). */
    static String device() {
        Locale l = Locale.getDefault();
        String lang = l.getLanguage();
        if (lang.equals("zh")) {
            String script = l.getScript(), country = l.getCountry();
            boolean traditional = script.equals("Hant")
                    || (script.isEmpty() && (country.equals("TW") || country.equals("HK") || country.equals("MO")));
            return traditional ? "zh-Hant" : "zh-Hans";
        }
        if (lang.equals("es") || lang.equals("en")) return lang;
        for (String c : COLUMNS)
            if (c.equals(lang)) return c;
        return "en";
    }

    static void setLanguage(String language) {
        override = "id".equals(language) ? "id" : null;
    }

    static boolean isIndonesian() {
        return "id".equals(override);
    }

    static String t(String spanish, String english) {
        if ("id".equals(override)) return INDONESIAN.containsKey(english) ? INDONESIAN.get(english) : english;
        if (DEVICE.equals("es")) return spanish;
        if (DEVICE.equals("en")) return english;
        String[] row = TABLE.get(english);
        if (row == null) return english;
        for (int k = 0; k < COLUMNS.length; k++)
            if (COLUMNS[k].equals(DEVICE)) return row[k];
        return english;
    }

    static String f(String spanish, String english, Object... args) {
        return String.format(Locale.getDefault(), t(spanish, english), args);
    }

    private static void putId(String english, String indonesian) { INDONESIAN.put(english, indonesian); }

    private static void put(String english, String... others) {
        if (others.length != COLUMNS.length) throw new IllegalArgumentException(english);
        TABLE.put(english, others);
    }

    static {
        // Options
        put("Text and subtitle language", "Langue des textes et sous-titres", "Sprache für Texte und Untertitel",
                "Lingua di testi e sottotitoli", "Idioma dos textos e legendas", "テキストと字幕の言語", "텍스트 및 자막 언어",
                "文本和字幕语言", "文字與字幕語言");
        put("Automatic (device language)", "Automatique (langue de l'appareil)", "Automatisch (Gerätesprache)",
                "Automatica (lingua del dispositivo)", "Automático (idioma do dispositivo)", "自動（端末の言語）",
                "자동 (기기 언어)", "自动（设备语言）", "自動（裝置語言）");
        put("Resolution", "Résolution", "Auflösung", "Risoluzione", "Resolução", "解像度", "해상도", "分辨率", "解析度");
        put("Interface", "Interface", "Benutzeroberfläche", "Interfaccia", "Interface", "インターフェース", "인터페이스",
                "界面", "介面");
        put("720p (faster)", "720p (plus rapide)", "720p (schneller)", "720p (più veloce)", "720p (mais rápida)",
                "720p（高速）", "720p (더 빠름)", "720p（更快）", "720p（較快）");
        put("1080p (sharp text)", "1080p (texte net)", "1080p (scharfer Text)", "1080p (testo nitido)",
                "1080p (texto nítido)", "1080p（くっきりした文字）", "1080p (선명한 텍스트)", "1080p（文字清晰）",
                "1080p（文字清晰）");
        put("Graphics", "Graphismes", "Grafik", "Grafica", "Gráficos", "グラフィック", "그래픽", "画质", "畫質");
        put("Low", "Bas", "Niedrig", "Bassa", "Baixo", "低", "낮음", "低", "低");
        put("Medium", "Moyens", "Mittel", "Media", "Médio", "中", "중간", "中", "中");
        put("High", "Élevés", "Hoch", "Alta", "Alto", "高", "높음", "高", "高");
        put("Frame rate", "Images par seconde", "Bildrate", "Fotogrammi al secondo", "Quadros por segundo",
                "フレームレート", "프레임 레이트", "帧率", "影格率");
        put("60 fps (experimental)", "60 fps (expérimental)", "60 fps (experimentell)", "60 fps (sperimentale)",
                "60 fps (experimental)", "60 fps（実験的）", "60 fps (실험적)", "60 fps（实验性）", "60 fps（實驗性）");
        put("Shadows", "Ombres", "Schatten", "Ombre", "Sombras", "影", "그림자", "阴影", "陰影");
        put("Shadow quality", "Qualité des ombres", "Schattenqualität", "Qualità delle ombre", "Qualidade das sombras",
                "影の品質", "그림자 품질", "阴影质量", "陰影品質");
        put("Low (0.5x - best performance)", "Basse (0.5x - meilleures performances)", "Niedrig (0.5x - beste Leistung)",
                "Bassa (0.5x - prestazioni migliori)", "Baixa (0.5x - melhor desempenho)", "低 (0.5x - 高性能)",
                "낮음 (0.5x - 최고 성능)", "低（0.5x - 最佳性能）", "低（0.5x - 最佳效能）");
        put("Original (1.0x)", "Originale (1.0x)", "Original (1.0x)", "Originale (1.0x)", "Original (1.0x)",
                "オリジナル (1.0x)", "원본 (1.0x)", "原始（1.0x）", "原始（1.0x）");
        put("Off", "Désactivé", "Aus", "Disattivato", "Desativado", "オフ", "끔", "关", "關");
        put("Fullscreen (stretch)", "Plein écran (étirer)", "Vollbild (strecken)", "Schermo intero (allarga)", "Tela cheia (esticar)", "\u5168\u753b\u9762\uff08\u5f15\u304d\u4f38\u3070\u3057\uff09", "\uc804\uccb4 \ud654\uba74 (\ub298\uc774\uae30)", "\u5168\u5c4f\uff08\u62c9\u4f38\uff09", "\u5168\u87a2\u5e55\uff08\u62c9\u4f38\uff09");
        put("Super resolution (FSR 1.0)", "Super-résolution (FSR 1.0)", "Superauflösung (FSR 1.0)",
                "Super risoluzione (FSR 1.0)", "Super resolução (FSR 1.0)", "超解像（FSR 1.0）",
                "초해상도 (FSR 1.0)", "超分辨率（FSR 1.0）", "超解析度（FSR 1.0）");
        put("On", "Activé", "An", "Attivato", "Ativado", "オン", "켬", "开", "開");
        put("FPS counter", "Compteur de FPS", "FPS-Anzeige", "Contatore FPS", "Contador de FPS", "FPS表示", "FPS 표시",
                "帧率显示", "FPS 顯示");
        put("On-screen controls", "Commandes tactiles", "Touch-Steuerung", "Comandi touch", "Controles na tela",
                "タッチ操作", "터치 컨트롤", "触屏按键", "觸控按鍵");
        put("Button size", "Taille des boutons", "Tastengröße", "Dimensione dei pulsanti", "Tamanho dos botões",
                "ボタンの大きさ", "버튼 크기", "按键大小", "按鍵大小");
        put("Small", "Petite", "Klein", "Piccola", "Pequeno", "小", "작게", "小", "小");
        put("Normal", "Normale", "Normal", "Normale", "Normal", "標準", "보통", "标准", "標準");
        put("Large", "Grande", "Groß", "Grande", "Grande", "大", "크게", "大", "大");
        put("Button opacity", "Opacité des boutons", "Deckkraft der Tasten", "Opacità dei pulsanti",
                "Opacidade dos botões", "ボタンの不透明度", "버튼 불투명도", "按键不透明度", "按鍵不透明度");
        put("Controls position", "Position des commandes", "Position der Steuerung", "Posizione dei comandi",
                "Posição dos controles", "操作ボタンの配置", "컨트롤 위치", "按键位置", "按鍵位置");
        put("Move", "Déplacer", "Verschieben", "Sposta", "Mover", "移動", "이동", "移动", "移動");
        put("Saves", "Sauvegardes", "Spielstände", "Salvataggi", "Jogos salvos", "セーブデータ", "저장 데이터", "存档",
                "存檔");
        put("Import", "Importer", "Importieren", "Importa", "Importar", "インポート", "가져오기", "导入", "匯入");
        put("Export", "Exporter", "Exportieren", "Esporta", "Exportar", "エクスポート", "내보내기", "导出", "匯出");
        // Status and the play button
        put("All-files access is needed to read the game data.",
                "L'accès à tous les fichiers est nécessaire pour lire les données du jeu.",
                "Für die Spieldaten wird Zugriff auf alle Dateien benötigt.",
                "Serve l'accesso a tutti i file per leggere i dati del gioco.",
                "É preciso o acesso a todos os arquivos para ler os dados do jogo.",
                "ゲームデータを読み込むには、すべてのファイルへのアクセス許可が必要です。",
                "게임 데이터를 읽으려면 모든 파일 액세스 권한이 필요합니다.",
                "需要“所有文件访问权限”才能读取游戏数据。",
                "需要「所有檔案存取權」才能讀取遊戲資料。");
        put("Grant access", "Autoriser l'accès", "Zugriff erlauben", "Concedi l'accesso", "Permitir acesso",
                "アクセスを許可", "액세스 허용", "授予权限", "授予權限");
        put("No game data found in Internal storage/%s (exefs, extract, spirv) from your own copy of the game.",
                "Aucune donnée de jeu dans Stockage interne/%s (exefs, extract, spirv) issue de votre propre copie du jeu.",
                "Keine Spieldaten in Interner Speicher/%s (exefs, extract, spirv) aus deiner eigenen Kopie des Spiels.",
                "Nessun dato di gioco in Memoria interna/%s (exefs, extract, spirv) dalla tua copia del gioco.",
                "Nenhum dado do jogo em Armazenamento interno/%s (exefs, extract, spirv) da sua própria cópia do jogo.",
                "内部ストレージ/%s に、ご自身のゲームから用意したデータ（exefs、extract、spirv）が見つかりません。",
                "내부 저장소/%s 에서 본인 소유 게임의 데이터(exefs, extract, spirv)를 찾을 수 없습니다.",
                "在 内部存储/%s 中找不到从你自己的游戏副本准备的数据（exefs、extract、spirv）。",
                "在 內部儲存空間/%s 中找不到從你自己的遊戲副本準備的資料（exefs、extract、spirv）。");
        put("Internal storage/%s/exefs/main is not Persona 5 Royal 1.0.0 (build %s). Copy the exefs of the base game, without the update.",
                "Stockage interne/%s/exefs/main n'est pas Persona 5 Royal 1.0.0 (build %s). Copiez l'exefs du jeu de base, sans la mise à jour.",
                "Interner Speicher/%s/exefs/main ist nicht Persona 5 Royal 1.0.0 (Build %s). Kopiere das exefs des Grundspiels, ohne das Update.",
                "Memoria interna/%s/exefs/main non è Persona 5 Royal 1.0.0 (build %s). Copia l'exefs del gioco base, senza l'aggiornamento.",
                "Armazenamento interno/%s/exefs/main não é Persona 5 Royal 1.0.0 (build %s). Copie o exefs do jogo base, sem a atualização.",
                "内部ストレージ/%s/exefs/main は Persona 5 Royal 1.0.0 ではありません（ビルド %s）。アップデートを含まない本体の exefs をコピーしてください。",
                "내부 저장소/%s/exefs/main 은(는) Persona 5 Royal 1.0.0 이 아닙니다(빌드 %s). 업데이트가 없는 기본 게임의 exefs 를 복사하세요.",
                "内部存储/%s/exefs/main 不是 Persona 5 Royal 1.0.0（版本 %s）。请复制不含更新的本体游戏的 exefs。",
                "內部儲存空間/%s/exefs/main 不是 Persona 5 Royal 1.0.0（版本 %s）。請複製不含更新的本體遊戲的 exefs。");
        put("Look again", "Chercher à nouveau", "Erneut suchen", "Cerca di nuovo", "Procurar de novo", "再検索",
                "다시 찾기", "重新查找", "重新尋找");
        put("Data ready: %s", "Données prêtes : %s", "Daten bereit: %s", "Dati pronti: %s", "Dados prontos: %s",
                "データ準備完了：%s", "데이터 준비됨: %s", "数据就绪：%s", "資料就緒：%s");
        put("Play", "Jouer", "Spielen", "Gioca", "Jogar", "プレイ", "플레이", "开始游戏", "開始遊戲");
        // Saves
        put("Import saves", "Importer des sauvegardes", "Spielstände importieren", "Importa salvataggi",
                "Importar jogos salvos", "セーブデータのインポート", "저장 데이터 가져오기", "导入存档", "匯入存檔");
        put("Pick a ZIP file or a folder with Persona 5 Royal saves (the DATA01, DATA02... and SYSTEM folders, as JKSV or "
                        + "Checkpoint export them, or the ZIP the Export button makes). Your current saves are copied "
                        + "aside first.",
                "Choisissez un fichier ZIP ou un dossier avec des sauvegardes de Persona 5 Royal (les dossiers DATA01, "
                        + "DATA02... et SYSTEM, tels que JKSV ou Checkpoint les exportent, ou le ZIP créé par le bouton "
                        + "Exporter). Vos sauvegardes actuelles sont copiées à part avant.",
                "Wähle eine ZIP-Datei oder einen Ordner mit Spielständen von Persona 5 Royal (die Ordner DATA01, "
                        + "DATA02... und SYSTEM, wie JKSV oder Checkpoint sie exportieren, oder die ZIP-Datei der "
                        + "Exportieren-Taste). Deine aktuellen Spielstände werden vorher gesichert.",
                "Scegli un file ZIP o una cartella con salvataggi di Persona 5 Royal (le cartelle DATA01, DATA02... e "
                        + "SYSTEM, come le esportano JKSV o Checkpoint, o lo ZIP creato dal pulsante Esporta). Prima "
                        + "viene fatta una copia dei salvataggi attuali.",
                "Escolha um arquivo ZIP ou uma pasta com jogos salvos de Persona 5 Royal (as pastas DATA01, DATA02... e "
                        + "SYSTEM, como o JKSV ou o Checkpoint exportam, ou o ZIP que o botão Exportar cria). Antes, é "
                        + "feita uma cópia dos seus jogos salvos atuais.",
                "Persona 5 Royal のセーブデータが入った ZIP ファイルまたはフォルダを選んでください（JKSV や Checkpoint "
                        + "が書き出す DATA01、DATA02…と SYSTEM フォルダ、またはエクスポートボタンで作った ZIP）。"
                        + "先に現在のセーブデータのコピーを取ります。",
                "Persona 5 Royal 저장 데이터가 든 ZIP 파일이나 폴더를 선택하세요 (JKSV나 Checkpoint가 내보내는 DATA01, "
                        + "DATA02... 및 SYSTEM 폴더, 또는 내보내기 버튼으로 만든 ZIP). 먼저 현재 저장 데이터를 따로 "
                        + "복사해 둡니다.",
                "请选择包含 Persona 5 Royal 存档的 ZIP 文件或文件夹（JKSV 或 Checkpoint 导出的 DATA01、DATA02… 和 "
                        + "SYSTEM 文件夹，或“导出”按钮生成的 ZIP）。会先备份你当前的存档。",
                "請選擇包含 Persona 5 Royal 存檔的 ZIP 檔案或資料夾（JKSV 或 Checkpoint 匯出的 DATA01、DATA02… 和 "
                        + "SYSTEM 資料夾，或「匯出」按鈕產生的 ZIP）。會先備份你目前的存檔。");
        put("ZIP file", "Fichier ZIP", "ZIP-Datei", "File ZIP", "Arquivo ZIP", "ZIP ファイル", "ZIP 파일", "ZIP 文件",
                "ZIP 檔案");
        put("Folder", "Dossier", "Ordner", "Cartella", "Pasta", "フォルダ", "폴더", "文件夹", "資料夾");
        put("Cancel", "Annuler", "Abbrechen", "Annulla", "Cancelar", "キャンセル", "취소", "取消", "取消");
        put("No saves found", "Aucune sauvegarde trouvée", "Keine Spielstände gefunden", "Nessun salvataggio trovato",
                "Nenhum jogo salvo encontrado", "セーブデータが見つかりません", "저장 데이터를 찾을 수 없음", "未找到存档",
                "找不到存檔");
        put("No Persona 5 Royal saves there: look for the DATA01, DATA02... or SYSTEM folders.",
                "Aucune sauvegarde de Persona 5 Royal ici : cherchez les dossiers DATA01, DATA02... ou SYSTEM.",
                "Dort sind keine Spielstände von Persona 5 Royal: suche die Ordner DATA01, DATA02... oder SYSTEM.",
                "Lì non ci sono salvataggi di Persona 5 Royal: cerca le cartelle DATA01, DATA02... o SYSTEM.",
                "Não há jogos salvos de Persona 5 Royal aí: procure as pastas DATA01, DATA02... ou SYSTEM.",
                "そこには Persona 5 Royal のセーブデータがありません。DATA01、DATA02…または SYSTEM フォルダを探してください。",
                "그곳에는 Persona 5 Royal 저장 데이터가 없습니다. DATA01, DATA02... 또는 SYSTEM 폴더를 찾으세요.",
                "那里没有 Persona 5 Royal 的存档：请找 DATA01、DATA02… 或 SYSTEM 文件夹。",
                "那裡沒有 Persona 5 Royal 的存檔：請找 DATA01、DATA02… 或 SYSTEM 資料夾。");
        put("system settings only", "réglages système uniquement", "nur Systemeinstellungen",
                "solo impostazioni di sistema", "apenas configurações do sistema", "システム設定のみ", "시스템 설정만",
                "仅系统设置", "僅系統設定");
        put("slots %s", "emplacements %s", "Plätze %s", "slot %s", "espaços %s", "スロット %s", "슬롯 %s", "存档位 %s",
                "存檔位 %s");
        put("\n\nYour previous saves are in user/%s.", "\n\nVos sauvegardes précédentes sont dans user/%s.",
                "\n\nDeine bisherigen Spielstände liegen in user/%s.", "\n\nI salvataggi precedenti sono in user/%s.",
                "\n\nSeus jogos salvos anteriores estão em user/%s.", "\n\n以前のセーブデータは user/%s にあります。",
                "\n\n이전 저장 데이터는 user/%s 에 있습니다.", "\n\n你之前的存档在 user/%s。", "\n\n你之前的存檔在 user/%s。");
        put("Saves imported", "Sauvegardes importées", "Spielstände importiert", "Salvataggi importati",
                "Jogos salvos importados", "セーブデータをインポートしました", "저장 데이터를 가져왔습니다", "存档已导入",
                "存檔已匯入");
        put("%d files (%s). Open them from Load Game.", "%d fichiers (%s). Ouvrez-les depuis Charger.",
                "%d Dateien (%s). Öffne sie über Laden.", "%d file (%s). Aprili da Carica partita.",
                "%d arquivos (%s). Abra-os em Carregar jogo.", "%d 個のファイル（%s）。ロードから開いてください。",
                "파일 %d개 (%s). 불러오기에서 여세요.", "%d 个文件（%s）。请从“读取存档”打开。",
                "%d 個檔案（%s）。請從「讀取存檔」開啟。");
        put("Import failed", "Échec de l'importation", "Import fehlgeschlagen", "Importazione non riuscita",
                "Falha na importação", "インポートできませんでした", "가져오기 실패", "导入失败", "匯入失敗");
        put("No saves", "Aucune sauvegarde", "Keine Spielstände", "Nessun salvataggio", "Nenhum jogo salvo",
                "セーブデータなし", "저장 데이터 없음", "没有存档", "沒有存檔");
        put("There are no saves yet.", "Il n'y a pas encore de sauvegarde.", "Es gibt noch keine Spielstände.",
                "Non ci sono ancora salvataggi.", "Ainda não há jogos salvos.", "まだセーブデータがありません。",
                "아직 저장 데이터가 없습니다.", "还没有存档。", "還沒有存檔。");
        put("Saves exported", "Sauvegardes exportées", "Spielstände exportiert", "Salvataggi esportati",
                "Jogos salvos exportados", "セーブデータをエクスポートしました", "저장 데이터를 내보냈습니다", "存档已导出",
                "存檔已匯出");
        put("Saved to Download/%s. The Import button takes it back as is.",
                "Enregistré dans Download/%s. Le bouton Importer le reprend tel quel.",
                "Gespeichert in Download/%s. Die Importieren-Taste übernimmt die Datei unverändert.",
                "Salvato in Download/%s. Il pulsante Importa lo riprende così com'è.",
                "Salvo em Download/%s. O botão Importar o aceita como está.",
                "Download/%s に保存しました。インポートボタンでそのまま読み込めます。",
                "Download/%s 에 저장했습니다. 가져오기 버튼으로 그대로 불러올 수 있습니다.",
                "已保存到 Download/%s。可用“导入”按钮原样导入。",
                "已儲存到 Download/%s。可用「匯入」按鈕原樣匯入。");
        put("Export failed", "Échec de l'exportation", "Export fehlgeschlagen", "Esportazione non riuscita",
                "Falha na exportação", "エクスポートできませんでした", "내보내기 실패", "导出失败", "匯出失敗");
        // The controls editor
        put("Drag the controls where you want them.\nThe d-pad and A B X Y move together. Red: they touch.",
                "Faites glisser les commandes où vous voulez.\nLa croix et A B X Y bougent ensemble. En rouge : elles se touchent.",
                "Ziehe die Tasten an die gewünschte Stelle.\nSteuerkreuz und A B X Y bewegen sich gemeinsam. Rot: sie berühren sich.",
                "Trascina i comandi dove vuoi.\nLa croce direzionale e A B X Y si muovono insieme. In rosso: si toccano.",
                "Arraste os controles para onde quiser.\nO direcional e A B X Y se movem juntos. Em vermelho: estão se tocando.",
                "操作ボタンを好きな位置へドラッグしてください。\n十字ボタンと A B X Y は一緒に動きます。赤：重なっています。",
                "컨트롤을 원하는 곳으로 끌어 놓으세요.\n방향 버튼과 A B X Y는 함께 움직입니다. 빨간색: 서로 닿음.",
                "把按键拖到你想要的位置。\n十字键和 A B X Y 会一起移动。红色：互相重叠。",
                "把按鍵拖到你想要的位置。\n十字鍵和 A B X Y 會一起移動。紅色：互相重疊。");
        put("Reset", "Réinitialiser", "Zurücksetzen", "Ripristina", "Restaurar", "リセット", "초기화", "重置", "重設");
        put("Save", "Enregistrer", "Speichern", "Salva", "Salvar", "保存", "저장", "保存", "儲存");
        put("Controls saved", "Commandes enregistrées", "Steuerung gespeichert", "Comandi salvati", "Controles salvos",
                "保存しました", "저장했습니다", "已保存", "已儲存");
        put("Could not write config.txt", "Impossible d'écrire config.txt", "config.txt konnte nicht geschrieben werden",
                "Impossibile scrivere config.txt", "Não foi possível gravar config.txt", "config.txt を書き込めませんでした",
                "config.txt 를 쓸 수 없습니다", "无法写入 config.txt", "無法寫入 config.txt");
        // The game file, its preparation and the icon
        put("Game file (.nsp / .xci)", "Fichier du jeu (.nsp / .xci)", "Spieldatei (.nsp / .xci)", "File del gioco (.nsp / .xci)", "Arquivo do jogo (.nsp / .xci)", "ゲームファイル (.nsp / .xci)", "게임 파일 (.nsp / .xci)", "游戏文件 (.nsp / .xci)", "遊戲檔案 (.nsp / .xci)");
        put("Choose", "Choisir", "Auswählen", "Scegli", "Escolher", "選択", "선택", "选择", "選擇");
        put("Keys (prod.keys)", "Clés (prod.keys)", "Schlüssel (prod.keys)", "Chiavi (prod.keys)", "Chaves (prod.keys)", "キー (prod.keys)", "키 (prod.keys)", "密钥 (prod.keys)", "金鑰 (prod.keys)");
        put("Icon", "Icône", "Symbol", "Icona", "Ícone", "アイコン", "아이콘", "图标", "圖示");
        put("Choose a picture", "Choisir une image", "Bild auswählen", "Scegli un'immagine", "Escolher uma imagem", "画像を選択", "이미지 선택", "选择图片", "選擇圖片");
        put("Choose your game file (a Persona 5 Royal 1.0.0 .nsp or .xci) and your prod.keys.", "Choisissez le fichier de votre jeu (un .nsp ou .xci de Persona 5 Royal 1.0.0) et votre prod.keys.", "Wähle deine Spieldatei (eine .nsp oder .xci von Persona 5 Royal 1.0.0) und deine prod.keys.", "Scegli il file del tuo gioco (un .nsp o .xci di Persona 5 Royal 1.0.0) e il tuo prod.keys.", "Escolha o arquivo do seu jogo (um .nsp ou .xci de Persona 5 Royal 1.0.0) e o seu prod.keys.", "ゲームファイル（Persona 5 Royal 1.0.0 の .nsp または .xci）と prod.keys を選んでください。", "게임 파일(Persona 5 Royal 1.0.0 의 .nsp 또는 .xci)과 prod.keys 를 선택하세요.", "请选择你的游戏文件（Persona 5 Royal 1.0.0 的 .nsp 或 .xci）和 prod.keys。", "請選擇你的遊戲檔案（Persona 5 Royal 1.0.0 的 .nsp 或 .xci）和 prod.keys。");
        put("Choose the game", "Choisir le jeu", "Spiel auswählen", "Scegli il gioco", "Escolher o jogo", "ゲームを選択", "게임 선택", "选择游戏", "選擇遊戲");
        put("The game file can no longer be read (%s): choose it again.", "Le fichier du jeu ne peut plus être lu (%s) : choisissez-le à nouveau.", "Die Spieldatei kann nicht mehr gelesen werden (%s): wähle sie erneut aus.", "Il file del gioco non è più leggibile (%s): sceglilo di nuovo.", "O arquivo do jogo não pode mais ser lido (%s): escolha-o de novo.", "ゲームファイル (%s) を読み込めなくなりました。もう一度選んでください。", "게임 파일(%s)을 더 이상 읽을 수 없습니다. 다시 선택하세요.", "无法再读取游戏文件（%s）：请重新选择。", "無法再讀取遊戲檔案（%s）：請重新選擇。");
        put("Your prod.keys file is missing.", "Il manque votre fichier prod.keys.", "Deine prod.keys-Datei fehlt.", "Manca il tuo file prod.keys.", "Falta o seu arquivo prod.keys.", "prod.keys ファイルがありません。", "prod.keys 파일이 없습니다.", "缺少你的 prod.keys 文件。", "缺少你的 prod.keys 檔案。");
        put("Choose prod.keys", "Choisir prod.keys", "prod.keys auswählen", "Scegli prod.keys", "Escolher prod.keys", "prod.keys を選択", "prod.keys 선택", "选择 prod.keys", "選擇 prod.keys");
        put("Game: %s. It needs preparing: once, a few minutes.", "Jeu : %s. Il doit être préparé : une seule fois, quelques minutes.", "Spiel: %s. Es muss vorbereitet werden: einmalig, einige Minuten.", "Gioco: %s. Va preparato: una sola volta, qualche minuto.", "Jogo: %s. Precisa ser preparado: só uma vez, alguns minutos.", "ゲーム：%s。準備が必要です（最初の一度だけ、数分）。", "게임: %s. 준비가 필요합니다(한 번만, 몇 분).", "游戏：%s。需要准备：仅一次，几分钟。", "遊戲：%s。需要準備：僅一次，幾分鐘。");
        put("Prepare the game", "Préparer le jeu", "Spiel vorbereiten", "Prepara il gioco", "Preparar o jogo", "ゲームを準備", "게임 준비", "准备游戏", "準備遊戲");
        put("Game ready: %s", "Jeu prêt : %s", "Spiel bereit: %s", "Gioco pronto: %s", "Jogo pronto: %s", "ゲームの準備完了：%s", "게임 준비됨: %s", "游戏就绪：%s", "遊戲就緒：%s");
        put("Not a game file", "Ce n'est pas un fichier de jeu", "Keine Spieldatei", "Non è un file di gioco", "Não é um arquivo de jogo", "ゲームファイルではありません", "게임 파일이 아닙니다", "不是游戏文件", "不是遊戲檔案");
        put("Choose the base game's .nsp or .xci file (not the update's).", "Choisissez le fichier .nsp ou .xci du jeu de base (pas celui de la mise à jour).", "Wähle die .nsp- oder .xci-Datei des Grundspiels (nicht die des Updates).", "Scegli il file .nsp o .xci del gioco base (non quello dell'aggiornamento).", "Escolha o arquivo .nsp ou .xci do jogo base (não o da atualização).", "本体ゲームの .nsp または .xci を選んでください（アップデートのものではありません）。", "기본 게임의 .nsp 또는 .xci 파일을 선택하세요(업데이트 파일이 아님).", "请选择本体游戏的 .nsp 或 .xci 文件（不是更新文件）。", "請選擇本體遊戲的 .nsp 或 .xci 檔案（不是更新檔案）。");
        put("Not a keys file", "Ce n'est pas un fichier de clés", "Keine Schlüsseldatei", "Non è un file di chiavi", "Não é um arquivo de chaves", "キーファイルではありません", "키 파일이 아닙니다", "不是密钥文件", "不是金鑰檔案");
        put("That file has no keys (header_key). Choose your console's prod.keys.", "Ce fichier ne contient pas les clés (header_key). Choisissez le prod.keys de votre console.", "Diese Datei enthält keine Schlüssel (header_key). Wähle die prod.keys deiner Konsole.", "Quel file non contiene le chiavi (header_key). Scegli il prod.keys della tua console.", "Esse arquivo não tem as chaves (header_key). Escolha o prod.keys do seu console.", "このファイルにはキー（header_key）がありません。お使いの本体の prod.keys を選んでください。", "이 파일에는 키(header_key)가 없습니다. 본체의 prod.keys 를 선택하세요.", "该文件不含密钥（header_key）。请选择你主机的 prod.keys。", "該檔案不含金鑰（header_key）。請選擇你主機的 prod.keys。");
        put("The game could not be opened", "Impossible d'ouvrir le jeu", "Das Spiel konnte nicht geöffnet werden", "Impossibile aprire il gioco", "Não foi possível abrir o jogo", "ゲームを開けませんでした", "게임을 열 수 없습니다", "无法打开游戏", "無法開啟遊戲");
        put("Your home screen does not support shortcuts.", "Votre écran d'accueil ne prend pas en charge les raccourcis.", "Dein Startbildschirm unterstützt keine Verknüpfungen.", "La tua schermata Home non supporta le scorciatoie.", "Sua tela inicial não aceita atalhos.", "ホーム画面がショートカットに対応していません。", "홈 화면이 바로가기를 지원하지 않습니다.", "你的主屏幕不支持快捷方式。", "你的主畫面不支援捷徑。");
        put("Accept the prompt to put the shortcut with your picture on the home screen. The icon in the app drawer stays: Android does not let an app change its own.", "Acceptez la demande pour placer le raccourci avec votre image sur l'écran d'accueil. L'icône du tiroir d'applications ne change pas : Android ne laisse pas une app changer la sienne.", "Bestätige die Anfrage, um die Verknüpfung mit deinem Bild auf den Startbildschirm zu legen. Das Symbol in der App-Übersicht bleibt: Android lässt Apps ihr eigenes nicht ändern.", "Accetta la richiesta per mettere la scorciatoia con la tua immagine nella schermata Home. L'icona nel cassetto delle app resta: Android non lascia che un'app cambi la propria.", "Aceite o aviso para colocar o atalho com sua imagem na tela inicial. O ícone na gaveta de apps continua: o Android não deixa um app mudar o próprio.", "表示される確認を許可すると、画像付きのショートカットがホーム画面に追加されます。アプリ一覧のアイコンは変わりません（Android ではアプリが自分のアイコンを変更できません）。", "확인 창을 수락하면 이미지가 들어간 바로가기가 홈 화면에 추가됩니다. 앱 서랍의 아이콘은 그대로입니다(Android 는 앱이 자신의 아이콘을 바꾸지 못하게 합니다).", "接受提示即可将带有你图片的快捷方式放到主屏幕。应用抽屉中的图标不变：Android 不允许应用更改自己的图标。", "接受提示即可將帶有你圖片的捷徑放到主畫面。應用程式抽屜中的圖示不變：Android 不允許應用程式更改自己的圖示。");
        put("That picture could not be used.", "Impossible d'utiliser cette image.", "Dieses Bild kann nicht verwendet werden.", "Impossibile usare quell'immagine.", "Não foi possível usar essa imagem.", "その画像は使用できませんでした。", "그 이미지를 사용할 수 없습니다.", "无法使用该图片。", "無法使用該圖片。");
        put("Preparing the game", "Préparation du jeu", "Spiel wird vorbereitet", "Preparazione del gioco", "Preparando o jogo", "ゲームを準備中", "게임 준비 중", "正在准备游戏", "正在準備遊戲");
        put("This is needed only once. Keep the app open until it ends (a few minutes).", "Une seule fois suffit. Laissez l'app ouverte jusqu'à la fin (quelques minutes).", "Das ist nur einmal nötig. Lass die App geöffnet, bis es fertig ist (einige Minuten).", "Serve una sola volta. Tieni l'app aperta finché non termina (qualche minuto).", "Só é preciso uma vez. Deixe o app aberto até terminar (alguns minutos).", "最初の一度だけ必要です。終わるまでアプリを開いたままにしてください（数分）。", "한 번만 필요합니다. 끝날 때까지 앱을 열어 두세요(몇 분).", "只需一次。请保持应用打开直到完成（几分钟）。", "只需一次。請保持應用程式開啟直到完成（幾分鐘）。");
        put("Back", "Retour", "Zurück", "Indietro", "Voltar", "戻る", "뒤로", "返回", "返回");
        put("Opening the game…", "Ouverture du jeu…", "Spiel wird geöffnet…", "Apertura del gioco…", "Abrindo o jogo…", "ゲームを開いています…", "게임을 여는 중…", "正在打开游戏…", "正在開啟遊戲…");
        put("Done. You can play now.", "Terminé. Vous pouvez jouer.", "Fertig. Du kannst jetzt spielen.", "Fatto. Ora puoi giocare.", "Pronto. Já pode jogar.", "完了しました。プレイできます。", "완료되었습니다. 이제 플레이할 수 있습니다.", "完成。现在可以玩了。", "完成。現在可以玩了。");
        put("The game could not be prepared: ", "Le jeu n'a pas pu être préparé : ", "Das Spiel konnte nicht vorbereitet werden: ", "Impossibile preparare il gioco: ", "Não foi possível preparar o jogo: ", "ゲームを準備できませんでした：", "게임을 준비할 수 없습니다: ", "无法准备游戏：", "無法準備遊戲：");
        put("Extracting the game's shaders (%d of %d)…", "Extraction des shaders du jeu (%d sur %d)…", "Shader des Spiels werden extrahiert (%d von %d)…", "Estrazione degli shader del gioco (%d di %d)…", "Extraindo os shaders do jogo (%d de %d)…", "ゲームのシェーダーを抽出中（%d / %d）…", "게임 셰이더 추출 중(%d / %d)…", "正在提取游戏着色器（%d / %d）…", "正在擷取遊戲著色器（%d / %d）…");
        put("Translating the shaders (%d of %d)…", "Traduction des shaders (%d sur %d)…", "Shader werden übersetzt (%d von %d)…", "Traduzione degli shader (%d di %d)…", "Traduzindo os shaders (%d de %d)…", "シェーダーを変換中（%d / %d）…", "셰이더 변환 중(%d / %d)…", "正在转换着色器（%d / %d）…", "正在轉換著色器（%d / %d）…");
        put("Finishing…", "Finalisation…", "Wird abgeschlossen…", "Completamento…", "Finalizando…", "仕上げ中…", "마무리 중…", "正在完成…", "正在完成…");
        // Indonesian launcher-only localization.
        putId("Text and subtitle language", "Bahasa Teks dan Subtitle");
        putId("Automatic (device language)", "Otomatis (bahasa perangkat)");
        putId("Resolution", "Resolusi");
        putId("Interface", "Antarmuka");
        putId("720p (faster)", "720p (lebih lancar)");
        putId("1080p (sharp text)", "1080p (teks lebih tajam)");
        putId("Graphics", "Grafis");
        putId("Low", "Rendah");
        putId("Medium", "Sedang");
        putId("High", "Tinggi");
        putId("Frame rate", "Laju bingkai");
        putId("60 fps (experimental)", "60 fps (eksperimental)");
        putId("Shadows", "Bayangan");
        putId("Shadow quality", "Kualitas bayangan");
        putId("Low (0.5x - best performance)", "Rendah (0,5x - performa terbaik)");
        putId("Original (1.0x)", "Asli (1,0x)");
        putId("Off", "Mati");
        putId("Fullscreen (stretch)", "Layar penuh (regangkan)");
        putId("Super resolution (FSR 1.0)", "Resolusi super (FSR 1.0)");
        putId("On", "Aktif");
        putId("FPS counter", "Penghitung FPS");
        putId("On-screen controls", "Kontrol layar sentuh");
        putId("Button size", "Ukuran tombol");
        putId("Small", "Kecil");
        putId("Normal", "Normal");
        putId("Large", "Besar");
        putId("Button opacity", "Opasitas tombol");
        putId("Controls position", "Posisi kontrol");
        putId("Move", "Pindahkan");
        putId("Saves", "Data simpanan");
        putId("Import", "Impor");
        putId("Export", "Ekspor");
        putId("All-files access is needed to read the game data.", "Izin akses ke semua file diperlukan untuk membaca data game.");
        putId("Grant access", "Berikan izin");
        putId("Look again", "Cari lagi");
        putId("Data ready: %s", "Data siap: %s");
        putId("Play", "Mainkan");
        putId("Import saves", "Impor data simpanan");
        putId("ZIP file", "File ZIP");
        putId("Folder", "Folder");
        putId("Cancel", "Batal");
        putId("No saves found", "Data simpanan tidak ditemukan");
        putId("No Persona 5 Royal saves there: look for the DATA01, DATA02... or SYSTEM folders.", "Tidak ada data simpanan Persona 5 Royal di sini. Cari folder DATA01, DATA02..., atau SYSTEM.");
        putId("system settings only", "hanya pengaturan sistem");
        putId("slots %s", "slot %s");
        putId("\n\nYour previous saves are in user/%s.", "\n\nData simpanan sebelumnya berada di user/%s.");
        putId("Saves imported", "Data simpanan berhasil diimpor");
        putId("%d files (%s). Open them from Load Game.", "%d file (%s). Buka melalui Muat Game.");
        putId("Import failed", "Impor gagal");
        putId("No saves", "Tidak ada data simpanan");
        putId("There are no saves yet.", "Belum ada data simpanan.");
        putId("Saves exported", "Data simpanan berhasil diekspor");
        putId("Saved to Download/%s. The Import button takes it back as is.", "Disimpan ke Download/%s. Gunakan tombol Impor untuk memulihkannya.");
        putId("Export failed", "Ekspor gagal");
        putId("Drag the controls where you want them.\nThe d-pad and A B X Y move together. Red: they touch.", "Seret kontrol ke posisi yang diinginkan.\nD-pad dan A B X Y bergerak bersama. Warna merah berarti saling bersentuhan.");
        putId("Reset", "Atur ulang");
        putId("Save", "Simpan");
        putId("Controls saved", "Kontrol disimpan");
        putId("Could not write config.txt", "Tidak dapat menulis config.txt");
        putId("Game file (.nsp / .xci)", "File game (.nsp / .xci)");
        putId("Choose", "Pilih");
        putId("Keys (prod.keys)", "Kunci (prod.keys)");
        putId("Icon", "Ikon");
        putId("Choose a picture", "Pilih gambar");
        putId("Choose the game", "Pilih game");
        putId("The game file can no longer be read (%s): choose it again.", "File game tidak dapat dibaca lagi (%s). Silakan pilih ulang.");
        putId("Your prod.keys file is missing.", "File prod.keys tidak ditemukan.");
        putId("Choose prod.keys", "Pilih prod.keys");
        putId("Game: %s. It needs preparing: once, a few minutes.", "Game: %s. Perlu disiapkan satu kali selama beberapa menit.");
        putId("Prepare the game", "Siapkan game");
        putId("Game ready: %s", "Game siap: %s");
        putId("Not a game file", "Bukan file game");
        putId("Choose the base game's .nsp or .xci file (not the update's).", "Pilih file .nsp atau .xci game dasar, bukan file pembaruannya.");
        putId("Not a keys file", "Bukan file kunci");
        putId("That file has no keys (header_key). Choose your console's prod.keys.", "File tersebut tidak berisi kunci (header_key). Pilih prod.keys dari konsol Anda.");
        putId("The game could not be opened", "Game tidak dapat dibuka");
        putId("Your home screen does not support shortcuts.", "Layar utama perangkat tidak mendukung pintasan.");
        putId("That picture could not be used.", "Gambar tersebut tidak dapat digunakan.");
        putId("Preparing the game", "Menyiapkan game");
        putId("This is needed only once. Keep the app open until it ends (a few minutes).", "Proses ini hanya diperlukan sekali. Biarkan aplikasi tetap terbuka hingga selesai (beberapa menit).");
        putId("Back", "Kembali");
        putId("Opening the game…", "Membuka game…");
        putId("Done. You can play now.", "Selesai. Game siap dimainkan.");
        putId("The game could not be prepared: ", "Game tidak dapat disiapkan: ");
        putId("Extracting the game's shaders (%d of %d)…", "Mengekstrak shader game (%d dari %d)…");
        putId("Translating the shaders (%d of %d)…", "Menerjemahkan shader (%d dari %d)…");
        putId("Finishing…", "Menyelesaikan…");

        // Launcher settings and navigation labels.
        putId("Text & Subtitle Language", "Bahasa Teks dan Subtitle");
        putId("3D Resolution", "Resolusi 3D");
        putId("3D scene render scale (UI stays crisp)", "Skala render 3D (antarmuka tetap tajam)");
        putId("Interface Resolution", "Resolusi Antarmuka");
        putId("720p is faster; 1080p renders sharper menus and portraits", "720p lebih ringan; 1080p menampilkan menu dan potret lebih tajam");
        putId("Sharpening & Upscaling", "Penajaman dan Peningkatan Resolusi");
        putId("CAS is fast & ring-free; FSR 1.0 upscales to native display", "CAS ringan tanpa efek lingkaran; FSR 1.0 meningkatkan resolusi ke ukuran layar");
        putId("Sharpening Strength", "Intensitas Penajaman");
        putId("Tunes CAS or FSR 1.0 sharpening intensity when enabled", "Mengatur tingkat penajaman CAS atau FSR 1.0 saat diaktifkan");
        putId("Anti-Aliasing (FXAA)", "Anti-Aliasing (FXAA)");
        putId("Smooths 3D stair-stepping jaggies with low GPU overhead", "Menghaluskan tepi objek 3D dengan beban GPU rendah");
        putId("Color Profile", "Profil Warna");
        putId("Zero-cost vibrance and contrast punch in the present pass", "Meningkatkan saturasi dan kontras tanpa biaya performa");
        putId("True Widescreen (Hor+)", "Layar Lebar Sejati (Hor+)");
        putId("Expands horizontal 3D FOV to fill 20:9 / 21:9 displays", "Memperluas sudut pandang horizontal 3D untuk layar 20:9 / 21:9");
        putId("Hor+ UI Framing", "Penyesuaian Antarmuka Hor+");
        putId("Keep UI undistorted 16:9 centered or stretch edge-to-edge", "Pertahankan antarmuka 16:9 di tengah atau regangkan hingga memenuhi layar");
        putId("Fullscreen Stretch", "Regangkan ke Layar Penuh");
        putId("Stretches 16:9 output to screen edges (disabled when Hor+ is on)", "Meregangkan tampilan 16:9 hingga ke tepi layar (nonaktif saat Hor+ digunakan)");
        putId("In-game text language (voice track is chosen in-game)", "Bahasa teks di dalam game (bahasa suara diatur dari dalam game)");
        putId("Frame Rate Cap", "Batas FPS");
        putId("30 fps target for stability; 60 fps is experimental", "30 fps lebih stabil; 60 fps masih eksperimental");
        putId("Async Replay Thread", "Thread Replay Asinkron");
        putId("Overlaps command recording and Vulkan replay across Big cores", "Menjalankan perekaman perintah dan replay Vulkan secara bersamaan pada core performa");
        putId("Texture Quality", "Kualitas Tekstur");
        putId("Texture mipmap LOD bias (Sharp uses -0.5 for crisper detail)", "Pengaturan LOD mipmap tekstur (Sharp memakai -0,5 untuk detail lebih tajam)");
        putId("Anisotropic Filtering", "Penyaringan Anisotropik");
        putId("Sharpens angled floors, streets & walls (4X is nearly free)", "Mempertajam lantai, jalan, dan dinding pada sudut miring (4X hampir tanpa beban tambahan)");
        putId("Dynamic Shadows", "Bayangan Dinamis");
        putId("Disabling skips shadow map passes (~9% GPU savings)", "Menonaktifkannya melewati proses shadow map (menghemat sekitar 9% beban GPU)");
        putId("Shadow Map Scale", "Skala Shadow Map");
        putId("0.5x half-resolution shadows when shadows are enabled", "Menggunakan resolusi bayangan setengah saat bayangan aktif");
        putId("Bloom Post-Processing", "Efek Bloom");
        putId("Disabling skips 12 HDR bloom blur passes per frame", "Menonaktifkannya melewati 12 proses blur HDR bloom setiap frame");
        putId("Crowd NPCs", "NPC Kerumunan");
        putId("Disabling removes background crowds for higher FPS in cities", "Menonaktifkan kerumunan latar untuk meningkatkan FPS di area kota");
        putId("FPS Counter", "Penghitung FPS");
        putId("Displays live frame rate overlay while playing", "Menampilkan FPS secara langsung saat bermain");
        putId("Debug Logging (nx.log)", "Log Debug (nx.log)");
        putId("Records engine & GPU details to nx.log (crashes are always logged automatically)", "Mencatat detail engine dan GPU ke nx.log (log kerusakan tetap direkam otomatis)");
        putId("Debug Trace Button (L0)", "Tombol Debug Trace (L0)");
        putId("Shows a top-center L0 button to capture GPU pass timings, draw trace & 1 aligned frame (.ppm)", "Menampilkan tombol L0 di bagian atas tengah untuk merekam waktu proses GPU, draw trace, dan satu frame (.ppm)");
        putId("HUD Texture Dump (.bin)", "Dump Tekstur HUD (.bin)");
        putId("Also dumps raw HUD/3D textures (.bin) when tapping L0 (large files)", "Juga menyimpan tekstur mentah HUD/3D (.bin) saat L0 ditekan (ukuran file besar)");
        putId("On-Screen Controls", "Kontrol Layar Sentuh");
        putId("Enable or disable the virtual touchscreen overlay", "Mengaktifkan atau menonaktifkan kontrol virtual di layar");
        putId("Hide Touch Controls", "Sembunyikan Kontrol Sentuh");
        putId("Keep touch controls invisible while still accepting touches", "Menyembunyikan tampilan kontrol sentuh tanpa menonaktifkan input");
        putId("Touch Stick Sensitivity", "Sensitivitas Analog Sentuh");
        putId("Response multiplier for the virtual left analog stick", "Pengali respons analog kiri virtual");
        putId("Touch Camera Sensitivity", "Sensitivitas Kamera Sentuh");
        putId("Rotation speed for touch camera drag", "Kecepatan putaran kamera saat layar digeser");
        putId("Physical Gamepad Layout", "Tata Letak Gamepad Fisik");
        putId("Face button mapping for Bluetooth / USB controllers", "Pemetaan tombol A/B/X/Y untuk kontroler Bluetooth atau USB");
        putId("DISPLAY", "TAMPILAN");
        putId("PERFORMANCE", "PERFORMA");
        putId("PLAY", "MAIN");
        putId("CONTROLS", "KONTROL");
        putId("FILES", "FILE");
        putId("MODS", "MOD");
        putId("SCALING", "SKALA");
        putId("ENHANCE", "PENINGKATAN");
        putId("FRAMING", "BINGKAI");
        putId("ENGINE", "ENGINE");
        putId("QUALITY", "KUALITAS");
        putId("LOGS", "LOG");
        putId("TOUCH", "LAYAR SENTUH");
        putId("GAMEPAD", "GAMEPAD");
        putId("On-Screen Controls Layout", "Tata Letak Kontrol Layar Sentuh");
        putId("Drag and position virtual buttons directly on screen", "Seret tombol virtual dan atur posisinya langsung di layar");
        putId("EDIT LAYOUT", "ATUR TATA LETAK");
        putId("DATA", "DATA");
        putId("APPEARANCE", "TAMPILAN");
        putId("Game File (.nsp / .xci)", "File Game (.nsp / .xci)");
        putId("Persona 5 Royal 1.0.0 base dump", "Dump dasar Persona 5 Royal 1.0.0");
        putId("CHOOSE", "PILIH");
        putId("Console Keys (prod.keys)", "Kunci Konsol (prod.keys)");
        putId("Required to decrypt .nsp / .xci files", "Diperlukan untuk mendekripsi file .nsp / .xci");
        putId("Save Data", "Data Simpanan");
        putId("Import ZIP/folder (JKSV / Checkpoint) or export backup to Download", "Impor ZIP/folder (JKSV / Checkpoint) atau ekspor cadangan ke Download");
        putId("IMPORT", "IMPOR");
        putId("EXPORT", "EKSPOR");
        putId("Custom GPU Driver", "Driver GPU Kustom");
        putId("System driver", "Driver sistem");
        putId("REMOVE", "HAPUS");
        putId("Launcher Wallpaper", "Wallpaper Launcher");
        putId("RESET", "ATUR ULANG");
        putId("Default Wallpaper Motion", "Animasi Wallpaper Bawaan");
        putId("Static freezes the default backdrop; Animated enables ribbons & gyro", "Statis membekukan wallpaper bawaan; Animasi mengaktifkan pita dan giroskop");
        putId("STATIC", "STATIS");
        putId("ANIMATED", "ANIMASI");
        putId("Halftone Style", "Gaya Halftone");
        putId("Ben-Day dot treatment on the Default Wallpaper", "Efek titik Ben-Day pada wallpaper bawaan");
        putId("RIBBONS", "PITA");
        putId("STAR HALO", "LINGKAR BINTANG");
        putId("OFF", "MATI");
        putId("Wallpaper Dim", "Peredupan Wallpaper");
        putId("Controls overlay darkness over your custom wallpaper", "Mengatur tingkat gelap lapisan kontrol di atas wallpaper kustom");
        putId("LIGHT", "TERANG");
        putId("MED", "SEDANG");
        putId("DARK", "GELAP");
        putId("Launcher Sound Effects", "Efek Suara Launcher");
        putId("P5-style UI clicks, tab swishes, and launch slash audio", "Suara klik antarmuka, perpindahan tab, dan efek peluncuran bergaya P5");
        putId("ON", "AKTIF");
        putId("Launcher Haptics", "Getaran Launcher");
        putId("Tactile vibration feedback on tabs, toggles, and PLAY", "Getaran saat berpindah tab, mengubah opsi, dan menekan MAIN");
        putId("Custom Home Shortcut Icon", "Ikon Pintasan Layar Utama");
        putId("Pins a home screen shortcut using your own picture", "Membuat pintasan layar utama menggunakan gambar pilihan Anda");
        putId("Debug Logs", "Log Debug");
        putId("Exports device info, settings, crash log, nx.log & logcat to Download/p5r-log.txt", "Mengekspor info perangkat, pengaturan, log kerusakan, nx.log, dan logcat ke Download/p5r-log.txt");
        putId("EXPORT LOGS", "EKSPOR LOG");
        putId("INSTALLED", "TERPASANG");
        putId("Mod Manager", "Pengelola Mod");
        putId("Import PATCH1.CPK and manage mod priority", "Impor PATCH1.CPK dan atur prioritas mod");
        putId("DELETE", "HAPUS");
        putId("No mods installed. Import a PATCH1.CPK file to get started.", "Belum ada mod. Impor file PATCH1.CPK untuk memulai.");
        putId("HIGHEST PRIORITY", "PRIORITAS TERTINGGI");
        putId("SELECTED", "DIPILIH");
        putId("SELECT", "PILIH");
        putId("Error", "Kesalahan");
        putId("Could not save mod enabled state.", "Tidak dapat menyimpan status aktif mod.");
        putId("Could not save mod load order", "Tidak dapat menyimpan urutan pemuatan mod");
        putId("Mod name", "Nama mod");
        putId("Mod Name", "Nama Mod");
        putId("Choose a name for this mod's folder.", "Tentukan nama untuk folder mod ini.");
        putId("CANCEL", "BATAL");
        putId("CONTINUE", "LANJUTKAN");
        putId("Invalid mod name", "Nama mod tidak valid");
        putId("A mod with that name already exists", "Mod dengan nama tersebut sudah ada");
        putId("Invalid path", "Lokasi tidak valid");
        putId("Invalid File", "File tidak valid");
        putId("The selected file must be named exactly PATCH1.CPK.", "Nama file yang dipilih harus tepat PATCH1.CPK.");
        putId("Mod imported", "Mod berhasil diimpor");
        putId("Import Failed", "Impor Gagal");
        putId("Mod deleted", "Mod dihapus");
        putId("Delete Failed", "Penghapusan Gagal");
        putId("TABS", "TAB");
        putId("MENU", "MENU");
        putId("HOME", "BERANDA");
        putId("ADJUST", "ATUR");
        putId("BTN", "TOMBOL");
        putId("OPEN", "BUKA");
        putId("System Driver", "Driver Sistem");
        putId("ACCESS REQUIRED", "IZIN DIPERLUKAN");
        putId("All-files access is required to read your Persona 5 Royal data.", "Izin akses ke semua file diperlukan untuk membaca data Persona 5 Royal.");
        putId("GRANT ACCESS", "BERI IZIN");
        putId("GAME FILE UNREADABLE", "FILE GAME TIDAK TERBACA");
        putId("CHOOSE GAME", "PILIH GAME");
        putId("MISSING PROD.KEYS", "PROD.KEYS TIDAK DITEMUKAN");
        putId("Select your console's prod.keys file to decrypt the game.", "Pilih file prod.keys dari konsol Anda untuk mendekripsi game.");
        putId("CHOOSE KEYS", "PILIH KUNCI");
        putId("PREPARATION NEEDED", "PERLU DISIAPKAN");
        putId("PREPARE GAME", "SIAPKAN GAME");
        putId("READY TO PLAY", "SIAP DIMAINKAN");
        putId("PLAY  ▶", "MAIN  ▶");
        putId("NO GAME DATA", "DATA GAME TIDAK DITEMUKAN");
        putId("Choose your Persona 5 Royal 1.0.0 .nsp / .xci and prod.keys.", "Pilih file .nsp / .xci Persona 5 Royal 1.0.0 dan prod.keys.");
        putId("UNSUPPORTED BUILD", "BUILD TIDAK DIDUKUNG");
        putId("CHECK AGAIN", "PERIKSA LAGI");
        putId("No game file selected", "Belum ada file game yang dipilih");
        putId("prod.keys installed", "prod.keys terpasang");
        putId("prod.keys not installed", "prod.keys belum terpasang");
        putId("Import Saves", "Impor Data Simpanan");
        putId("Pick a ZIP file or folder with Persona 5 Royal saves (DATA01, DATA02... and SYSTEM). Your current saves are backed up first.", "Pilih file ZIP atau folder berisi data simpanan Persona 5 Royal (DATA01, DATA02..., dan SYSTEM). Data simpanan saat ini akan dicadangkan terlebih dahulu.");
        putId("ZIP FILE", "FILE ZIP");
        putId("FOLDER", "FOLDER");
        putId("No Persona 5 Royal saves found there: look for DATA01, DATA02... or SYSTEM.", "Data simpanan Persona 5 Royal tidak ditemukan. Cari folder DATA01, DATA02..., atau SYSTEM.");
        putId("Wallpaper applied", "Wallpaper diterapkan");
        putId("Wallpaper", "Wallpaper");
        putId("Could not load that image.", "Tidak dapat memuat gambar tersebut.");
        putId("Default wallpaper restored", "Wallpaper bawaan dipulihkan");
        putId("Custom image active", "Gambar kustom aktif");
        putId("Default Wallpaper", "Wallpaper Bawaan");
        putId("System driver restored", "Driver sistem dipulihkan");
        putId("No .so file inside", "Tidak ada file .so di dalamnya");
        putId("Driver imported", "Driver berhasil diimpor");
        putId("Driver import failed", "Impor driver gagal");
        putId("Translation installed to mods/translation/ (PATCH1.CPK)", "Terjemahan dipasang ke mods/translation/ (PATCH1.CPK)");
        putId("Logs exported to Download/p5r-log.txt", "Log diekspor ke Download/p5r-log.txt");
        putId("Share log file", "Bagikan file log");
        putId("Automatic", "Otomatis");
        putId("English", "Inggris");
        putId("Español", "Spanyol");
        putId("Français", "Prancis");
        putId("Deutsch", "Jerman");
        putId("Italiano", "Italia");
        putId("日本語", "日本");
        putId("한국어", "Korea");
        putId("简体中文", "Mandarin Sederhana");
        putId("繁體中文", "Mandarin Tradisional");
        putId("AUTO", "OTOMATIS");
        putId("NO", "TIDAK");
        putId("YES", "YA");
        putId("DEFAULT", "BAWAAN");
        putId("VIVID", "CERAH");
        putId("P5 POP", "P5 POP");
        putId("SUBTLE", "HALUS");
        putId("STRONG", "KUAT");
        putId("SHARP", "TAJAM");
        putId("LOW", "RENDAH");
        putId("HIGH", "TINGGI");
        putId("ASYNC", "ASINKRON");
        putId("SYNC", "SINKRON");
        putId("30 FPS", "30 FPS");
        putId("60 FPS", "60 FPS");
        putId("720P", "720P");
        putId("1080P", "1080P");

        // Remaining launcher labels.
        putId("Accept the prompt to pin the shortcut with your picture to your home screen.", "Terima permintaan untuk menambahkan pintasan dengan gambar pilihan Anda ke layar utama.");
        putId("Button Size", "Ukuran Tombol");
        putId("Scale of virtual touchscreen buttons", "Mengatur ukuran tombol virtual di layar.");
        putId("Button Opacity", "Opasitas Tombol");
        putId("Transparency of on-screen touch controls", "Mengatur tingkat transparansi kontrol sentuh di layar.");


        // Indonesian translations for c28 launcher additions and remaining English fallbacks.
        putId("OVERLAY", "LAPISAN");
        putId("Quick Save Backup & Restore", "Cadangkan dan Pulihkan Data Simpanan");
        putId("Local snapshots of user/save", "Cadangan lokal dari user/save");
        putId("BACKUP", "CADANGKAN");
        putId("RESTORE", "PULIHKAN");
        putId("Shader & Pipeline Cache", "Cache Shader dan Pipeline");
        putId("No cache files", "Tidak ada file cache");
        putId("CLEAR", "HAPUS");
        putId("Shader Bundle (shaders.pak)", "Paket Shader (shaders.pak)");
        putId("Not checked", "Belum diperiksa");
        putId("PACK", "KEMAS");
        putId("PRIORITY ", "PRIORITAS ");
        putId("FILE CONFLICT", "KONFLIK FILE");
        putId("Could not analyze mod file conflicts.", "Tidak dapat menganalisis konflik file antar-mod.");
        putId("No file conflicts between enabled mods.", "Tidak ada konflik file di antara mod yang aktif.");
        putId("FILE CONFLICTS", "KONFLIK FILE");
        putId("Data folder: ", "Folder data: ");
        putId("SHARE", "BAGIKAN");
        putId("Share save backup", "Bagikan cadangan data simpanan");
        putId("Error sharing: ", "Gagal membagikan: ");
        putId("Storage permission required", "Izin penyimpanan diperlukan");
        putId("System data only · import ZIP/folder or export to Download", "Hanya data sistem · impor ZIP/folder atau ekspor ke Download");
        putId("No saves yet · import ZIP/folder (JKSV / Checkpoint)", "Belum ada data simpanan · impor ZIP/folder (JKSV / Checkpoint)");
        putId("No local backups · creates instant snapshots in user/save_backup_*", "Belum ada cadangan lokal · buat cadangan cepat di user/save_backup_*");
        putId("There are no saves to back up yet.", "Belum ada data simpanan yang dapat dicadangkan.");
        putId("Backup failed", "Pencadangan gagal");
        putId("No local backups", "Tidak ada cadangan lokal");
        putId("No backups found in user/save_backup_*. Tap BACKUP first.", "Cadangan tidak ditemukan di user/save_backup_*. Tekan CADANGKAN terlebih dahulu.");
        putId("Restore Local Backup", "Pulihkan Cadangan Lokal");
        putId("Confirm Restore", "Konfirmasi Pemulihan");
        putId("Restore failed", "Pemulihan gagal");
        putId("Selected backup is empty.", "Cadangan yang dipilih kosong.");
        putId("Backup restored", "Cadangan berhasil dipulihkan");
        putId("%.1f MB cached", "%.1f MB tersimpan dalam cache");
        putId("No shader cache to clear", "Tidak ada cache shader untuk dihapus");
        putId("Delete %.1f MB of compiled GPU cache (pipelines_*.bin and shaders_cache.pak). Keeps your saves, prewarm keys (.keys), shaders.pak, and game files.", "Hapus %.1f MB cache GPU yang telah dikompilasi (pipelines_*.bin dan shaders_cache.pak). Data simpanan, kunci prewarm (.keys), shaders.pak, dan file game tetap aman.");
        putId("Clear Shader Cache", "Hapus Cache Shader");
        putId("Cache cleared (%.1f MB freed)", "Cache dihapus (%.1f MB ruang dibebaskan)");
        putId("Packed (%.1f MB) - ready", "Dikemas (%.1f MB) - siap");
        putId("Packed (%.1f MB) - tap PACK to finish cleanup", "Dikemas (%.1f MB) - tekan KEMAS untuk menyelesaikan pembersihan");
        putId("Loose .spv files - tap PACK to optimize & consolidate", "File .spv terpisah - tekan KEMAS untuk mengoptimalkan dan menggabungkannya");
        putId("No shaders imported yet", "Belum ada shader yang diimpor");
        putId("Shaders are already packed into shaders.pak", "Shader sudah dikemas ke dalam shaders.pak");
        putId("No loose shader files found to pack", "Tidak ditemukan file shader terpisah untuk dikemas");
        putId("Pack & Clean Shaders", "Kemas dan Bersihkan Shader");
        putId("Optimizes, deduplicates, and packs all loose .spv files and results.tsv into one shaders.pak (takes ~1-2 min). Keeps your saves, keys (.keys), and import.txt. Needs ~350 MB free temporarily.", "Mengoptimalkan, menghapus duplikasi, dan mengemas semua file .spv terpisah beserta results.tsv ke dalam satu shaders.pak (sekitar 1–2 menit). Data simpanan, kunci (.keys), dan import.txt tetap aman. Membutuhkan sekitar 350 MB ruang kosong sementara.");
        putId("Error importing CPK: ", "Gagal mengimpor CPK: ");
        putId("Error exporting logs: ", "Gagal mengekspor log: ");
        putId("Mods are loaded from bottom to top. The top entry has the highest priority and overrides conflicting files from lower entries.", "Mod dimuat dari urutan bawah ke atas. Entri paling atas memiliki prioritas tertinggi dan akan menggantikan file yang bertentangan dari entri di bawahnya.");
        putId("You can also install mods manually by placing them in Persona 5 Royal/mods/ using this folder structure: Mod Name/romfs/CPK/PATCH1.CPK", "Anda juga dapat memasang mod secara manual dengan menempatkannya di Persona 5 Royal/mods/ menggunakan struktur folder berikut: Nama Mod/romfs/CPK/PATCH1.CPK");
        putId("Cannot read %s. Please select the file again.", "Tidak dapat membaca %s. Silakan pilih file tersebut lagi.");
        putId("Game: %s. One-time shader translation is needed.", "Game: %s. Shader perlu diterjemahkan satu kali.");
        putId("exefs/main build %s is not base P5R 1.0.0.", "Build exefs/main %s bukan P5R 1.0.0 versi dasar.");
        putId("%d save slot(s) · import ZIP/folder or export to Download", "%d slot data simpanan · impor ZIP/folder atau ekspor ke Download");
        putId("%d local backup(s) · latest %s", "%d cadangan lokal · terbaru %s");
        putId("Saved to Download/%s. Use Import to restore.", "Disimpan ke Download/%s. Gunakan tombol Impor untuk memulihkannya.");
        putId("Backup saved to user/%s", "Cadangan disimpan di user/%s");
        putId("%d slots", "%d slot");
        putId("Restore backup %s into user/save. Your current saves are automatically backed up first.", "Pulihkan cadangan %s ke user/save. Data simpanan saat ini akan dicadangkan terlebih dahulu secara otomatis.");
        putId("\n\nYour previous saves were backed up to user/%s.", "\n\nData simpanan sebelumnya dicadangkan ke user/%s.");
        putId("%d files restored (%s).", "%d file berhasil dipulihkan (%s).");
        putId("%s\n\nClose the app completely and start it again.", "%s\n\nTutup aplikasi sepenuhnya, lalu buka kembali.");

        putId("PRIORITY %d", "PRIORITAS %d");
        putId("Data folder: %s", "Folder data: %s");

        // Additional launcher, shader preparation, and control-editor text.
        putId("PACKING SHADERS", "MENGEMAS SHADER");
        putId("PREPARING THE GAME", "MENYIAPKAN GAME");
        putId("SHADERS.PAK · ONE-TIME", "SHADERS.PAK · SEKALI SAJA");
        putId("SHADERS · ONE-TIME", "SHADER · SEKALI SAJA");
        putId("Optimizes, deduplicates, and consolidates loose .spv files into one shaders.pak bundle. Keep the app open until it finishes.", "Mengoptimalkan, menghapus duplikasi, dan menggabungkan file .spv menjadi satu paket shaders.pak. Biarkan aplikasi tetap terbuka hingga selesai.");
        putId("BACK", "KEMBALI");
        putId("Scanning shader folder...", "Memindai folder shader...");
        putId("Opening the game...", "Membuka game...");
        putId("Done.", "Selesai.");
        putId("Could not pack shaders.pak: ", "Tidak dapat mengemas shaders.pak: ");
        putId("Extracting the game's shaders (%d of %d)...", "Mengekstrak shader game (%d dari %d)...");
        putId("Translating the shaders (%d of %d)...", "Mengonversi shader (%d dari %d)...");
        putId("Optimizing and packing shaders (%d of %d)...", "Mengoptimalkan dan mengemas shader (%d dari %d)...");
        putId("Finishing...", "Menyelesaikan...");
        putId("Cleaning loose files (%d of %d)...", "Membersihkan file lepas (%d dari %d)...");
        putId("UNDO", "URUNGKAN");
        putId("SAVE", "SIMPAN");
        putId("ABXY: GROUP", "ABXY: KELOMPOK");
        putId("ABXY: FREE", "ABXY: BEBAS");
        putId("SNAP: OFF", "KISI: NONAKTIF");
        putId("SNAP: FINE", "KISI: RAPAT");
        putId("SNAP: COARSE", "KISI: RENGGANG");
        putId("SHOW", "TAMPILKAN");
        putId("HIDE", "SEMBUNYIKAN");

        putId("ALL ASYNC", "SEMUA ASINKRON");
        putId("COMPACT", "RINGKAS");
        putId("FULL", "PENUH");
        putId("LARGE", "BESAR");
        putId("SMALL", "KECIL");
        putId("SMART", "CERDAS");
        putId("START", "MULAI");
        putId("Bottom Center", "Bawah Tengah");
        putId("Bottom Left", "Bawah Kiri");
        putId("Bottom Right", "Bawah Kanan");
        putId("Top Center", "Atas Tengah");
        putId("Top Left", "Atas Kiri");
        putId("Top Right", "Atas Kanan");


        // Remaining Indonesian launcher messages found during the full UI-string audit.
        putId("The game already ran in this process. Restart the launcher to apply the driver change.",
                "Game sudah dijalankan dalam proses aplikasi ini. Mulai ulang launcher untuk menerapkan perubahan driver.");
        putId("RESTART", "MULAI ULANG");
        putId("LATER", "NANTI");
        putId("\n\nYour previous saves are in user/%s.",
                "\n\nData simpanan sebelumnya berada di user/%s.");
        putId("\n\nYour previous saves were backed up to user/%s.",
                "\n\nData simpanan sebelumnya telah dicadangkan ke user/%s.");
        putId("%s\n\nThe game already ran in this process. Restart the launcher to apply the new driver.",
                "%s\n\nGame sudah dijalankan dalam proses aplikasi ini. Mulai ulang launcher untuk menerapkan driver baru.");
        putId("Driver active: %s", "Driver aktif: %s");


        // Full Indonesian launcher and achievements UI coverage.
        putId("ACHIEVEMENTS", "PENCAPAIAN");
        putId("Drag and arrange touch buttons wherever they feel comfortable", "Seret dan atur tombol sentuh ke posisi yang nyaman");
        putId("ABOUT", "TENTANG");
        putId("Select your Persona 5 Royal 1.0.0 game file", "Pilih file game Persona 5 Royal 1.0.0");
        putId("Your prod.keys file needed to read the game file", "File prod.keys diperlukan untuk membaca file game");
        putId("Import saves from a ZIP or folder, or export a backup to Downloads", "Impor data simpanan dari ZIP atau folder, atau ekspor cadangan ke Download");
        putId("Achievements Data", "Data Pencapaian");
        putId("Not synced yet", "Belum disinkronkan");
        putId("CLEAR ICONS", "HAPUS IKON");
        putId("Static saves battery; Animated adds moving ribbons and tilt motion", "Statis menghemat baterai; Animasi menambahkan pita bergerak dan efek kemiringan");
        putId("Comic-style dot pattern shown on the default background", "Pola titik bergaya komik pada latar belakang bawaan");
        putId("Darkens your custom wallpaper so menu text stays easy to read", "Menggelapkan wallpaper khusus agar teks menu tetap mudah dibaca");
        putId("Turns menu clicks and navigation sound effects on or off", "Mengaktifkan atau menonaktifkan suara klik menu dan navigasi");
        putId("Light vibration feedback when tapping tabs, options, and PLAY", "Getaran ringan saat mengetuk tab, opsi, dan tombol MAIN");
        putId("Adds a shortcut to your home screen using any picture you pick", "Menambahkan pintasan ke layar utama menggunakan gambar pilihan Anda");
        putId("Saves device info, settings, and crash logs to Download/p5r-log.txt for bug reports", "Menyimpan info perangkat, pengaturan, dan log kerusakan ke Download/p5r-log.txt untuk laporan bug");
        putId("Persona 5 Royal Android - Optimized Fork (", "Persona 5 Royal Android - Fork Teroptimasi (");
        putId("Maintained & optimized by Chakeyy · GPL-3.0 License (Chakeyy/p5r-android)", "Dikelola dan dioptimalkan oleh Chakeyy · Lisensi GPL-3.0 (Chakeyy/p5r-android)");
        putId("Upstream P5R Android Port", "Port Android P5R Asli");
        putId("Brandon04Gonzalez - Original Persona 5 Royal Android port base (MIT)", "Brandon04Gonzalez - Basis awal port Persona 5 Royal Android (MIT)");
        putId("Switch Runtime Base", "Basis Runtime Switch");
        putId("BelmanteGu (Projeto Belmante) - Super Mario Bros. Wonder Recomp runtime (MIT)", "BelmanteGu (Projeto Belmante) - Runtime recomp Super Mario Bros. Wonder (MIT)");
        putId("Shader Translator (Maxwell -> SPIR-V)", "Penerjemah Shader (Maxwell -> SPIR-V)");
        putId("Ryujinx / Ryubing - Shader translator compiled via .NET NativeAOT (MIT)", "Ryujinx / Ryubing - Penerjemah shader yang dikompilasi melalui .NET NativeAOT (MIT)");
        putId("Custom Adreno Driver Loader", "Pemuat Driver Adreno Kustom");
        putId("Billy Laws (bylaws) - libadrenotools for custom Turnip/Vulkan drivers (BSD-2)", "Billy Laws (bylaws) - libadrenotools untuk driver Turnip/Vulkan kustom (BSD-2)");
        putId("SUB-TABS", "SUBTAB");
        putId(" unlocked", " terbuka");
        putId("icons synced", "ikon disinkronkan");
        putId("no NSP icons", "tidak ada ikon NSP");
        putId("Reset Achievements", "Atur Ulang Pencapaian");
        putId("This clears saved achievement progress, pinned target, and revealed spoilers. Your game saves are NOT touched.", "Ini menghapus progres pencapaian tersimpan, target yang disematkan, dan spoiler yang telah ditampilkan. Data simpanan game TIDAK akan diubah.");
        putId("Achievement progress reset", "Progres pencapaian telah diatur ulang");
        putId("Clear NSP Icons", "Hapus Ikon NSP");
        putId("Removes extracted Thieves Den metadata and icons so you can re-sync cleanly from your NSP. Unlocked progress is kept.", "Menghapus metadata dan ikon Thieves Den hasil ekstraksi agar dapat disinkronkan ulang dari NSP. Progres yang telah terbuka tetap disimpan.");
        putId("Thieves Den icons cleared", "Ikon Thieves Den telah dihapus");
        putId(" · by Chakeyy", " · oleh Chakeyy");
        putId("EARNED", "DIPEROLEH");
        putId("Hidden Story Trophy", "Trofi Cerita Tersembunyi");
        putId("Tap to reveal this story milestone.", "Ketuk untuk menampilkan pencapaian cerita ini.");
        putId("< BACK", "< KEMBALI");
        putId("TROPHIES", "TROFI");
        putId("THIEVES DEN", "THIEVES DEN");
        putId("ALL", "SEMUA");
        putId("SYNC DATA", "SINKRONKAN DATA");
        putId("TEST", "UJI");
        putId("LOCKED", "TERKUNCI");
        putId("Search trophy or award...", "Cari trofi atau penghargaan...");
        putId("DAILY", "HARIAN");
        putId("CONFIDANT", "CONFIDANT");
        putId("BATTLE", "PERTARUNGAN");
        putId("PALACE", "ISTANA");
        putId("RECENT", "TERBARU");
        putId("CLOSEST", "TERDEKAT");
        putId("TIER / P", "TINGKAT / P");
        putId("ORDER", "URUTAN");
        putId("Default Order", "Urutan Bawaan");
        putId("Recently Unlocked", "Baru Dibuka");
        putId("Closest to Unlock", "Paling Dekat untuk Dibuka");
        putId("Tier / P-Medals", "Tingkat / Medali P");
        putId("Sort By", "Urutkan Berdasarkan");
        putId("SORT", "URUTKAN");
        putId("SUB-TAB", "SUBTAB");
        putId("CAT", "KAT");
        putId("FILTER", "FILTER");
        putId("SETTINGS", "PENGATURAN");
        putId("GOLD TROPHY", "TROFI EMAS");
        putId("Journey Completed", "Perjalanan Selesai");
        putId("Exemplary Teamwork", "Kerja Sama Tim Teladan");
        putId("THIEVES DEN AWARD", "PENGHARGAAN THIEVES DEN");
        putId("Pick your game file and prod.keys first in Files.", "Pilih file game dan prod.keys terlebih dahulu di menu File.");
        putId("SYNCING GAME DATA...", "MENYINKRONKAN DATA GAME...");
        putId("Loading Thieves Den award names and icons from your game file...", "Memuat nama penghargaan dan ikon Thieves Den dari file game...");
        putId("SYNC ERROR", "KESALAHAN SINKRONISASI");
        putId("Awards and icons synced.", "Penghargaan dan ikon berhasil disinkronkan.");
        putId("NOT SYNCED", "BELUM DISINKRONKAN");
        putId("LOAD A SAVE TO SYNC", "MUAT DATA SIMPANAN UNTUK SINKRONISASI");
        putId("Open the game and load your save data once (not just the title screen) to sync your earned Trophies and Thieves Den progress.", "Buka game dan muat data simpanan Anda sekali (bukan hanya layar judul) untuk menyinkronkan trofi yang diperoleh dan progres Thieves Den.");
        putId("SYNC GAME DATA", "SINKRONKAN DATA GAME");
        putId("Tap SYNC DATA on the left to load Thieves Den award names and icons from your game file.", "Ketuk SINKRONKAN DATA di sebelah kiri untuk memuat nama penghargaan dan ikon Thieves Den dari file game.");
        putId("No Thieves Den data loaded yet. Tap SYNC DATA.", "Data Thieves Den belum dimuat. Ketuk SINKRONKAN DATA.");
        putId("No achievements match this filter.", "Tidak ada pencapaian yang cocok dengan filter ini.");
        putId("Unlocked on ", "Terbuka pada ");
        putId("Synced from save data", "Disinkronkan dari data simpanan");
        putId("Locked", "Terkunci");
        putId("This story trophy is hidden to avoid spoilers. Tap REVEAL to view it.", "Trofi cerita ini disembunyikan untuk menghindari spoiler. Ketuk TAMPILKAN untuk melihatnya.");
        putId("Complete", "Selesai");
        putId("remaining", "tersisa");
        putId("REVEAL", "TAMPILKAN");
        putId("HIDE SPOILER", "SEMBUNYIKAN SPOILER");
        putId("UNPIN", "LEPAS SEMATAN");
        putId("PIN TARGET", "SEMATKAN TARGET");
        putId("CLOSE", "TUTUP");
        putId("ACHIEVEMENT SETTINGS", "PENGATURAN PENCAPAIAN");
        putId("HIDDEN", "TERSEMBUNYI");
        putId("SHOWN", "DITAMPILKAN");
        putId("TOP C", "ATAS TENGAH");
        putId("TOP L", "ATAS KIRI");
        putId("TOP R", "ATAS KANAN");
        putId("BOT C", "BAWAH TENGAH");
        putId("Popups", "Notifikasi");
        putId("Size", "Ukuran");
        putId("Position", "Posisi");
        putId("Sound", "Suara");
        putId("Volume", "Volume");
        putId("Story Spoilers", "Spoiler Cerita");
        putId("DONE", "SELESAI");
        putId("Indonesian (launcher only)", "Bahasa Indonesia (hanya launcher)");
        putId("INDONESIA (LAUNCHER ONLY)", "BAHASA INDONESIA (HANYA LAUNCHER)");
        putId("QUICK MENU", "MENU CEPAT");
        putId("CONTROLS", "KONTROL");
        putId("DISPLAY", "TAMPILAN");
        putId("EXIT TO LAUNCHER", "KEMBALI KE LAUNCHER");
        putId("Shader cache will be saved before exiting. Any unsaved in-game progress will be lost.", "Cache shader akan disimpan sebelum keluar. Progres game yang belum disimpan akan hilang.");
        putId("STAY", "TETAP BERMAIN");
        putId("EXIT", "KELUAR");
        putId("Swipe from the left edge for Quick Menu", "Geser dari tepi kiri untuk membuka Menu Cepat");
        putId("Touch Stick Drag-Recenter", "Geser untuk memusatkan ulang stik sentuh");
        putId("Follows your thumb if you drag past the edge of the virtual left stick", "Stik kiri mengikuti ibu jari saat digeser melewati batas area stik virtual");
        putId("Motion Controls (Darts)", "Kontrol Gerak (Darts)");
        putId("Use sticks, your phone's gyroscope, or both to aim in the Darts minigame", "Gunakan stik, giroskop ponsel, atau keduanya untuk membidik saat bermain Darts");
        putId("Gyro Sensitivity", "Sensitivitas Giroskop");
        putId("Adjusts how fast gyroscope tilting moves your aim in Darts", "Mengatur kecepatan gerakan bidikan saat ponsel dimiringkan di Darts");
        putId("Physical Stick Deadzone", "Deadzone Stik Fisik");
        putId("Ignores tiny thumbstick drift on worn physical controllers", "Mengabaikan gerakan kecil akibat drift pada stik kontroler yang aus");
        putId("Recommended Preset", "Preset Rekomendasi");
        putId("Apply tuned settings matched to your device RAM tier", "Terapkan pengaturan yang disesuaikan dengan kapasitas RAM perangkat");
        putId("Low RAM (4 GB) - Max Stability", "RAM Rendah (4 GB) - Stabilitas Maksimal");
        putId("Balanced (6-8 GB) - Recommended", "Seimbang (6-8 GB) - Direkomendasikan");
        putId("High Quality (8+ GB) - 60 FPS / Visual", "Kualitas Tinggi (8+ GB) - 60 FPS / Visual");
        putId("Preset applied: ", "Preset diterapkan: ");
        putId("Touch Haptics", "Haptik Sentuh");
        putId("Darts Motion", "Kontrol Gerak Darts");
        putId("Game Vibration", "Getaran Game");
        putId("Gamepad Layout", "Tata Letak Kontroler");
        putId("Perf Overlay", "Overlay Performa");
        putId("Aspect / Stretch", "Rasio / Peregangan");
        putId("Achievement Popups", "Notifikasi Pencapaian");
        putId("INVIS", "SEMBUNYI");
        putId("STICK", "STIK");
        putId("GYRO", "GIRO");
        putId("BOTH", "KEDUANYA");
        putId("COMP", "RINGKAS");
        putId("STD", "STANDAR");
        putId("POP", "KONTRAS");
        // Complete Indonesian translations for remaining display, performance, controls, and Quick Menu options.
        putId("360P", "360P");
        putId("480P", "480P");
        putId("540P", "540P");
        putId("CAS", "CAS");
        putId("FSR 1.0", "FSR 1.0");
        putId("HOR+", "HOR+");
        putId("16:9", "16:9");
        putId("Dynamic Resolution (3D)", "Resolusi Dinamis (3D)");
        putId("Reduces 3D render scale under load while keeping the UI sharp", "Mengurangi skala render 3D saat beban tinggi tanpa mengaburkan antarmuka");
        putId("Indonesio (solo launcher)", "Bahasa Indonesia (hanya launcher)");
        putId("INDONESIO (SOLO LAUNCHER)", "BAHASA INDONESIA (HANYA LAUNCHER)");
        putId("Shader Compilation", "Kompilasi Shader");
        putId("Smart keeps UI/shadows synchronous; Async reduces hitches but may show surfaces late", "Mode Cerdas menjaga antarmuka dan bayangan tetap sinkron; Asinkron mengurangi patah-patah tetapi beberapa objek mungkin terlambat muncul");
        putId("Vulkan Push Descriptors", "Push Descriptors Vulkan");
        putId("Auto enables the extension on supported GPUs; Off uses the classic path", "Otomatis mengaktifkan ekstensi pada GPU yang mendukung; Mati menggunakan metode standar");
        putId("2X", "2X");
        putId("4X", "4X");
        putId("8X", "8X");
        putId("16X", "16X");
        putId("Mipmap Filtering", "Penyaringan Mipmap");
        putId("Auto keeps trilinear on base textures (Mali); Bilinear saves max GPU", "Otomatis mempertahankan trilinear pada tekstur dasar (Mali); Bilinear mengurangi beban GPU semaksimal mungkin");
        putId("BILINEAR", "BILINEAR");
        putId("0.5X", "0,5X");
        putId("1.0X", "1,0X");
        putId("Crowd Density", "Kepadatan Kerumunan");
        putId("Controls how many background pedestrians appear in busy cities like Shibuya", "Mengatur jumlah pejalan kaki latar yang muncul di area ramai seperti Shibuya");
        putId("25%", "25%");
        putId("50%", "50%");
        putId("100%", "100%");
        putId("Performance Overlay", "Overlay Performa");
        putId("Shows live FPS, battery temp, power draw, and stats while playing", "Menampilkan FPS, suhu baterai, konsumsi daya, dan statistik secara langsung saat bermain");
        putId("SIMPLE", "SEDERHANA");
        putId("Overlay Position", "Posisi Overlay");
        putId("Where the performance overlay sits on screen", "Mengatur posisi overlay performa pada layar");
        putId("Overlay Size", "Ukuran Overlay");
        putId("Adjusts the on-screen overlay size", "Mengatur ukuran overlay pada layar");
        putId("Overlay Background", "Latar Overlay");
        putId("Dark uses a translucent box; Transparent shows outlined text only", "Gelap menggunakan kotak transparan; Transparan hanya menampilkan teks dengan garis tepi");
        putId("TRANSP.", "TRANSPARAN");
        putId("Shows a pop-up banner on screen when you unlock a trophy or award", "Menampilkan pemberitahuan saat Anda membuka trofi atau penghargaan");
        putId("Popup Size", "Ukuran Notifikasi");
        putId("Changes how big achievement pop-ups look on screen", "Mengatur ukuran notifikasi pencapaian pada layar");
        putId("Popup Position", "Posisi Notifikasi");
        putId("Chooses where achievement pop-ups appear on screen", "Mengatur posisi munculnya notifikasi pencapaian");
        putId("Popup Sound", "Suara Notifikasi");
        putId("Plays a unique sound when unlocking Trophies or Thieves Den awards", "Memutar suara khusus saat membuka Trofi atau penghargaan Thieves Den");
        putId("Popup Volume", "Volume Notifikasi");
        putId("Adjusts how loud achievement pop-up sounds play", "Mengatur volume suara notifikasi pencapaian");
        putId("75%", "75%");
        putId("NORMAL", "NORMAL");
        putId("85%", "85%");
        putId("Joystick Smoothing", "Penghalusan Joystick");
        putId("Adaptive filtering for smoother movement and camera turns", "Penyaringan adaptif untuk gerakan dan putaran kamera yang lebih halus");
        putId("Touch Button Haptics", "Haptik Tombol Sentuh");
        putId("Short pulse when pressing virtual buttons or D-pad directions", "Getaran singkat saat menekan tombol virtual atau arah D-pad");
        putId("In-game HD Rumble vibration strength on phone motor or controller", "Kekuatan getaran HD Rumble dalam game pada motor ponsel atau kontroler");
        putId("125%", "125%");
        putId("150%", "150%");
        putId("200%", "200%");
        putId("250%", "250%");
        putId("NINTENDO", "NINTENDO");
        putId("XBOX / PC", "XBOX / PC");
        putId("5%", "5%");
        putId("10%", "10%");
        putId("15%", "15%");
        putId("20%", "20%");
        putId("APPLY", "TERAPKAN");
        putId("QUICK MENU  -  Swipe from the left edge (touch) or press - and + together (controller)", "MENU CEPAT  -  Geser dari tepi kiri layar atau tekan - dan + bersamaan pada kontroler");

        // Dynamic search result message used by Achievements.
        putId("No results for \"%s\".", "Tidak ada hasil untuk \"%s\".");

        // Indonesian localization for all 53 launcher trophy titles and descriptions.
        putId("All Milestones Earned", "Semua Pencapaian Diraih");
        putId("First Palace Cleared", "Istana Pertama Ditaklukkan");
        putId("Second Palace Cleared", "Istana Kedua Ditaklukkan");
        putId("Third Palace Cleared", "Istana Ketiga Ditaklukkan");
        putId("Fourth Palace Cleared", "Istana Keempat Ditaklukkan");
        putId("Fifth Palace Cleared", "Istana Kelima Ditaklukkan");
        putId("Sixth Palace Cleared", "Istana Keenam Ditaklukkan");
        putId("Seventh Palace Cleared", "Istana Ketujuh Ditaklukkan");
        putId("Mementos Depths Cleared", "Kedalaman Mementos Ditaklukkan");
        putId("Every Palace Conquered", "Semua Istana Ditaklukkan");
        putId("First Persona Awakened", "Persona Pertama Terbangkitkan");
        putId("Team Formed", "Tim Terbentuk");
        putId("First Request Complete", "Permintaan Pertama Diselesaikan");
        putId("Top Exam Score", "Nilai Ujian Tertinggi");
        putId("All Social Stats Maxed", "Semua Statistik Sosial Maksimal");
        putId("Hangout Spot Visited", "Tempat Berkumpul Dikunjungi");
        putId("Special Bond Started", "Ikatan Khusus Dimulai");
        putId("First Bond Maxed", "Ikatan Pertama Dimaksimalkan");
        putId("Ally Persona Evolved", "Persona Rekan Berevolusi");
        putId("Persona Negotiated", "Persona Direkrut Melalui Negosiasi");
        putId("First Baton Pass", "Baton Pass Pertama");
        putId("Disaster Chain Victory", "Kemenangan Rantai Bencana");
        putId("Grappling Hook Used", "Pengait Digunakan");
        putId("Technical Hit Scored", "Serangan Teknis Berhasil");
        putId("Ruler Accessory Claimed", "Aksesori Penguasa Diperoleh");
        putId("Treasure Demon Caught", "Demon Harta Karun Ditangkap");
        putId("Showtime Executed", "Showtime Dilakukan");
        putId("Flowers Traded", "Bunga Ditukarkan");
        putId("Stamps Redeemed", "Stempel Ditukarkan");
        putId("Mementos Cognition Maxed", "Kognisi Mementos Dimaksimalkan");
        putId("Mementos Anomaly Found", "Anomali Mementos Ditemukan");
        putId("Reaper Defeated", "Sang Penuai Dikalahkan");
        putId("First Fusion Executed", "Fusi Pertama Dilakukan");
        putId("Group Fusion Performed", "Fusi Kelompok Dilakukan");
        putId("Lockdown Incense Used", "Dupa Lockdown Digunakan");
        putId("Gallows Ritual Used", "Ritual Tiang Gantungan Dilakukan");
        putId("Fusion Alarm Ritual", "Ritual Alarm Fusi Dilakukan");
        putId("Electric Chair Ritual", "Ritual Kursi Listrik Dilakukan");
        putId("Cafe Cleaned Up", "Kafe Dibersihkan");
        putId("Part-Time Shift Worked", "Giliran Kerja Paruh Waktu Diselesaikan");
        putId("Batting Cage Hit", "Pukulan di Kandang Bisbol Berhasil");
        putId("Bathhouse Heat Endured", "Panas Pemandian Berhasil Ditahan");
        putId("Lottery Prize Won", "Hadiah Lotre Dimenangkan");
        putId("Crane Game Prize Won", "Hadiah Mesin Capit Dimenangkan");
        putId("Old Clothes Sold", "Pakaian Bekas Terjual");
        putId("Darts Game Played", "Permainan Dart Dimainkan");
        putId("Billiards Game Played", "Biliar Dimainkan");
        putId("Jazz Club Visited", "Klub Jazz Dikunjungi");
        putId("Temple Meditation Done", "Meditasi di Kuil Dilakukan");
        putId("Firearm Customized", "Senjata Api Dimodifikasi");
        putId("First Fish Caught", "Ikan Pertama Ditangkap");
        putId("Special Cafe Menu", "Menu Spesial Kafe");
        putId("Unlock all other 52 trophy milestones.", "Buka seluruh 52 pencapaian trofi lainnya.");
        putId("Complete the first Palace arc.", "Selesaikan alur Istana pertama.");
        putId("Complete the second Palace arc.", "Selesaikan alur Istana kedua.");
        putId("Complete the third Palace arc.", "Selesaikan alur Istana ketiga.");
        putId("Complete the fourth Palace arc.", "Selesaikan alur Istana keempat.");
        putId("Complete the fifth Palace arc.", "Selesaikan alur Istana kelima.");
        putId("Complete the sixth Palace arc.", "Selesaikan alur Istana keenam.");
        putId("Complete the seventh Palace arc.", "Selesaikan alur Istana ketujuh.");
        putId("Reach and clear the depths of Mementos.", "Capai dan taklukkan bagian terdalam Mementos.");
        putId("Complete every Palace in the game.", "Selesaikan seluruh Istana dalam game.");
        putId("Watch the ending of the story.", "Saksikan akhir cerita.");
        putId("Obtain your starter Persona.", "Dapatkan Persona pertamamu.");
        putId("Officially form your team of thieves.", "Bentuk tim pencuri secara resmi.");
        putId("Clear a Mementos target request.", "Selesaikan permintaan target di Mementos.");
        putId("Finish at the top of the class on exams.", "Raih nilai tertinggi di kelas dalam ujian.");
        putId("Raise every social stat to maximum rank.", "Tingkatkan seluruh statistik sosial ke tingkat maksimum.");
        putId("Visit a hangout location with a friend.", "Kunjungi tempat berkumpul bersama teman.");
        putId("Begin a romantic relationship with a confidant.", "Mulai hubungan romantis dengan seorang confidant.");
        putId("Reach maximum rank with any confidant.", "Capai tingkat maksimum dengan salah satu confidant.");
        putId("Trigger a party member's Persona evolution.", "Picu evolusi Persona salah satu anggota tim.");
        putId("Recruit a Persona through battle negotiation.", "Rekrut Persona melalui negosiasi saat bertarung.");
        putId("Pass a turn in battle using Baton Pass.", "Oper giliran saat bertarung menggunakan Baton Pass.");
        putId("Defeat foes with a volatile enemy blast.", "Kalahkan musuh menggunakan ledakan berantai dari musuh.");
        putId("Use the grappling hook inside a Palace.", "Gunakan pengait di dalam Istana.");
        putId("Land a Technical hit in combat.", "Lakukan serangan Teknis yang berhasil dalam pertarungan.");
        putId("Collect a Palace ruler's skill accessory.", "Dapatkan aksesori kemampuan milik penguasa Istana.");
        putId("Capture a Treasure Demon.", "Tangkap Demon Harta Karun.");
        putId("Perform a team Showtime finisher.", "Lakukan serangan pamungkas Showtime bersama tim.");
        putId("Exchange flowers at the Mementos shop.", "Tukarkan bunga di toko Mementos.");
        putId("Redeem stamps inside Mementos.", "Tukarkan stempel di dalam Mementos.");
        putId("Max out every Mementos cognition upgrade.", "Maksimalkan seluruh peningkatan kognisi Mementos.");
        putId("Encounter an unusual Mementos floor anomaly.", "Temukan anomali tak biasa pada lantai Mementos.");
        putId("Defeat the Reaper in Mementos.", "Kalahkan Sang Penuai di Mementos.");
        putId("Perform a standard two-Persona fusion.", "Lakukan fusi standar dua Persona.");
        putId("Perform a multi-Persona group fusion.", "Lakukan fusi kelompok dengan beberapa Persona.");
        putId("Apply incense to a Persona in lockdown.", "Gunakan dupa pada Persona yang sedang dikurung.");
        putId("Strengthen a Persona via the gallows ritual.", "Perkuat Persona melalui ritual tiang gantungan.");
        putId("Complete a Velvet Room ritual during an alarm.", "Selesaikan ritual di Velvet Room saat alarm fusi aktif.");
        putId("Itemize a Persona using the electric chair.", "Ubah Persona menjadi item menggunakan kursi listrik.");
        putId("Tidy up the cafe after hours.", "Rapikan kafe setelah jam operasional.");
        putId("Complete a shift at a part-time job.", "Selesaikan satu giliran kerja paruh waktu.");
        putId("Score a hit at the batting cages.", "Pukul bola dengan tepat di kandang bisbol.");
        putId("Stay in the bathhouse through extreme heat.", "Bertahan di pemandian saat suhu sangat panas.");
        putId("Win a prize from the lottery stand.", "Menangkan hadiah dari stan lotre.");
        putId("Win a plush prize from the crane machine.", "Menangkan hadiah boneka dari mesin capit.");
        putId("Sell old clothing at the thrift shop.", "Jual pakaian bekas di toko barang preloved.");
        putId("Finish a round of darts with allies.", "Selesaikan satu ronde dart bersama rekan.");
        putId("Play a game of billiards.", "Mainkan satu permainan biliar.");
        putId("Spend an evening at the jazz club.", "Habiskan malam di klub jazz.");
        putId("Meditate at the temple in Kichijoji.", "Bermeditasilah di kuil Kichijoji.");
        putId("Modify a firearm at the airsoft shop.", "Modifikasi senjata api di toko airsoft.");
        putId("Reel in a catch at the fishing pond.", "Tangkap ikan di kolam pemancingan.");
        putId("Order the special menu at the maid cafe.", "Pesan menu spesial di maid cafe.");
        putId("PIN", "SEMAT");
        putId("PLATINUM", "PLATINA");
        putId("GOLD", "EMAS");
        putId("SILVER", "PERAK");
        putId("BRONZE", "PERUNGGU");
        putId("AWARD", "PENGHARGAAN");
        putId("No game NSP selected", "File NSP game belum dipilih");
        putId("Cannot create achievements folder", "Tidak dapat membuat folder pencapaian");
        putId("Cannot open game NSP", "Tidak dapat membuka file NSP game");
        putId("Extraction failed", "Ekstraksi gagal");

        putId("PINNED", "DISEMATKAN");
        putId("UNLOCKED", "TERBUKA");
        putId("prod.keys missing", "File prod.keys belum tersedia");
        // Chakeyy v1.2.0: Indonesian strings for SGSR, screenshots, and controller remapping.
        putId("CAS is lightweight; FSR 1.0 improves low resolutions; SGSR is tuned for 540p/720p", "CAS ringan; FSR 1.0 meningkatkan resolusi rendah; SGSR dioptimalkan untuk 540p/720p");
        putId("On-Screen Screenshot Button", "Tombol Screenshot di Layar");
        putId("Adds a movable camera button (customize in Edit Layout); saves PNGs to Pictures/Persona 5 Royal", "Menambahkan tombol kamera yang dapat dipindahkan melalui Atur Tata Letak; screenshot PNG disimpan ke Pictures/Persona 5 Royal");
        putId("Include FPS in Screenshots", "Sertakan FPS dalam Screenshot");
        putId("Includes the active FPS performance counter inside saved screenshots", "Menyertakan penghitung FPS yang sedang aktif di dalam screenshot");
        putId("Hide HUD in Screenshots", "Sembunyikan HUD dalam Screenshot");
        putId("Captures only the 3D world without the 2D HUD (auto-falls back on 2D/menu screens)", "Hanya menangkap dunia 3D tanpa HUD 2D (otomatis kembali normal pada layar 2D/menu)");
        putId("Upscale / Sharpen", "Upscaling / Penajaman");
        putId("Sharpen Strength", "Intensitas Penajaman");
        putId("Screenshot HUD", "HUD Screenshot");
        putId("CONTROLLER REMAPPER", "PEMETAAN KONTROLER");
        putId("01 BUTTONS", "01 TOMBOL");
        putId("02 SHORTCUTS", "02 PINTASAN");
        putId("RESET DEFAULTS", "PULIHKAN DEFAULT");
        putId("Tap a button or press A to rebind", "Ketuk tombol atau tekan A untuk menetapkan ulang");
        putId("AWAITING INPUT", "MENUNGGU INPUT");
        putId("DISABLE", "NONAKTIFKAN");
        putId("FACE BUTTONS", "TOMBOL AKSI");
        putId("SHOULDERS & TRIGGERS", "BUMPER & PEMICU");
        putId("SYSTEM & STICKS", "SISTEM & STIK");
        putId("D-PAD", "TOMBOL ARAH");
        putId("APP SHORTCUTS (SINGLE BUTTON OR 2-BUTTON CHORD)", "PINTASAN APLIKASI (SATU TOMBOL ATAU KOMBINASI DUA TOMBOL)");
        putId("Toggle Quick Menu", "Buka/Tutup Menu Cepat");
        putId("Capture Screenshot", "Ambil Screenshot");
        putId("CUSTOM MAP", "PEMETAAN KUSTOM");
        putId("SCREENSHOT", "SCREENSHOT");
        putId("HOLDING: ", "MENAHAN: ");
        putId("Quick Menu: ", "Menu Cepat: ");
        putId(" | Shot: ", " | Screenshot: ");
        putId(" | Custom map", " | Pemetaan kustom");
        putId("OLED True Black", "OLED Hitam Pekat");
        putId("NATURAL sRGB", "sRGB Alami");
        putId("P4G Golden", "P4G Emas");
        putId("P3R Reload", "P3R Reload");
        putId("SHINKAI Daylight", "Shinkai Siang");
        putId("NEON Cyber", "Neon Siber");
        putId("FILM 35mm", "Film 35mm");
        putId("NOIR Red", "Noir Merah");
        putId("DUOTONE Ink", "Tinta Duotone");
        putId("TRINITRON CRT", "Trinitron CRT");
        // Additional Indonesian strings for v1.2.0 launcher sub-panels and remapper guidance.
        putId("Overlay Appearance", "Tampilan Overlay");
        putId("CUSTOMIZE", "SESUAIKAN");
        putId("Popup Style & Sound", "Gaya dan Suara Notifikasi");
        putId("Touch Appearance", "Tampilan Kontrol Sentuh");
        putId("Stick, Camera & Vibration", "Stik, Kamera, dan Getaran");
        putId("Darts Motion Controls", "Kontrol Gerak Darts");
        putId("Controller Remapper & Shortcuts", "Pemetaan Kontroler dan Pintasan");
        putId("REMAP", "PETAKAN ULANG");
        putId("REMAP PAD", "PETAKAN KONTROLER");
        putId("SFX Off", "Efek Suara Mati");
        putId("Invisible", "Tidak Terlihat");
        putId("Visible", "Terlihat");
        putId("Smooth", "Halus");
        putId("Raw", "Langsung");
        putId("Stick ", "Stik ");
        putId("Cam ", "Kamera ");
        putId("Vib ", "Getaran ");
        putId("Tip: For a 2-button chord (e.g. SELECT + R1), hold the first button then press the second. For a single button (e.g. SHARE), press and release it.\nScreenshots are saved directly to Pictures/Persona 5 Royal.", "Untuk kombinasi dua tombol (misalnya SELECT + R1), tahan tombol pertama lalu tekan tombol kedua. Untuk satu tombol (misalnya SHARE), tekan lalu lepaskan.\nScreenshot disimpan langsung ke Pictures/Persona 5 Royal.");
        putId("Press a controller button, or hold 2 buttons together to bind a chord.", "Tekan tombol kontroler, atau tahan dua tombol bersamaan untuk menetapkan kombinasi.");
        putId("Press any button, trigger, or D-pad direction on your physical controller...", "Tekan tombol, pemicu, atau arah D-pad apa pun pada kontroler fisik...");
    }
}
