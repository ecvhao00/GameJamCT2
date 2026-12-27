# Steam 유저 인구수 상위 5개국 조사 & 5개 언어 번역본 (Items 2 & 3)

> **⚠️ 중요 지침 (Codex / 개발자 필독)**:
> 본 번역본은 **텍스트 보관용**입니다. **아직 인게임 코드나 에셋에 적용하지 마세요.** 게임 완성 후 로컬라이제이션 단계에서 일괄 적용합니다.

---

## 1. Steam 전체 유저 규모 및 국가별 인구수 TOP 5 조사 (Item 2)

### 1.1 Steam 플랫폼 전체 규모 (2025–2026 기준)
Valve는 국가별 실시간 절대 계정 수를 공식 대시보드로 상시 공개하지 않으므로, Valve 공식 발표·SteamDB 동시접속 기록·Steam Hardware & Software Survey·외부 시장 분석(Gamalytic / GameDiscoverCo / World Population Review / SQ Magazine / Gitnux)을 교차 집계했습니다.

- **역대 최고 동시접속자 수 (All-Time Peak Concurrent Users)**: **4,350만+ 명** (`43,505,724`, SteamDB 기준)
- **월간 활성 이용자 수 (MAU)**: **약 1억 4,000만 ~ 1억 4,700만+ 명** 추정 *(Valve 마지막 공식 연간 발표치는 2021년 1억 3,200만 명)*
- **일간 활성 이용자 수 (DAU)**: **약 6,900만+ 명** 추정

### 1.2 Steam 유저 인구수 상위 5개국 (단일 국가 기준)

| 순위 | 국가 | 추정 활성 유저 수 | 전체 비중(추정) | 대응 번역 언어 (BCP-47) | 시장 특성 |
| :---: | :--- | :---: | :---: | :--- | :--- |
| **1** | **중국 (China)** | **4,000만+ 명** | **~25% – 30%** | **중국어 간체 (`zh-CN`, 简体中文)** | 활성 동시접속·리뷰 볼륨 최상위. PC방·인디/물리 챌린지 게임 스트리밍 반응 매우 강함 |
| **2** | **미국 (United States)** | **3,000만 – 3,500만+ 명** | **~20% – 22%** | **영어 (`en-US`, English)** | 매출 최상위 핵심 시장이자 글로벌 공용어(영미권·유럽·동남아 전반 커버) |
| **3** | **러시아 (Russia)** | **1,200만 – 1,500만 명** | **~8% – 10%** | **러시아어 (`ru-RU`, Русский)** | PC 게임 비중이 압도적인 전통 강국, 하드코어 물리·플랫포머 선호도 높음 |
| **4** | **브라질 (Brazil)** | **700만 – 900만 명** | **~5% – 6%** | **포르투갈어-브라질 (`pt-BR`, Português)** | 남미 최대 PC 게임 허브, 인디·코미디 액션 게임 커뮤니티 활성화 |
| **5** | **독일 (Germany)** | **500만 – 600만 명** | **~4% – 4.5%** | **독일어 (`de-DE`, Deutsch)** | 유럽 본토 최대 Steam 유저·매출 시장, 시뮬레이션·정밀 물리 게임 선호 |

> **참고 — Steam Hardware Survey 언어 점유율과의 차이**:
> 스팀 클라이언트 언어 조사(2026년 10월 스냅샷 기준)에서는 영어(~39.0%) · 중국어 간체(~22.0%, 월별 표본에 따라 22~50% 변동) · 러시아어(~10.1%) · **스페인어(~5.7%, 스페인+멕시코+중남미 다수 국가 합산)** · 브라질 포르투갈어(~4.5%) 순입니다. 본 문서는 요청하신 **'단일 국가 인구수 TOP 5'** 기준에 따라 **중국어 간체 · 영어 · 러시아어 · 브라질 포르투갈어 · 독일어** 5개 언어를 제작했습니다. *(추후 출시 직전 스페인어 `es-419`를 6순위로 추가하면 스팀 언어 점유율 ~85% 이상 커버 가능)*

---

## 2. 인게임 전체 텍스트 5개 언어 번역본 (Item 3 — 텍스트 전용)

> 추출 대상: `StageData.h`, `CourierHUD.cpp`, `CourierMenuHUD.cpp`, `Delivery.cpp`, `Docs/SpringDrop_Tips.txt` 전수

### 2.1 타이틀 · 메인 메뉴 · 설정 · 스킨 · 공통 UI

| Key | 한국어 (원문) | 简体中文 (zh-CN) | English (en-US) | Русский (ru-RU) | Português-BR (pt-BR) | Deutsch (de-DE) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `TITLE_MAIN` | Amazing Vending Machine Delivery Action | 惊奇自动贩卖机特快配送大作战 | Amazing Vending Machine Delivery Action | Безумный экшен доставки автомата | Ação Insana de Entrega da Máquina | Verrückte Automaten-Lieferaktion |
| `TITLE_SUB` | 두근두근 현관 특급 배달 대작전! | 心跳加速！玄关特快配送大作战！ | Heart-Pounding Front-Porch Express Delivery! | Бешеная экспресс-доставка до порога! | Operação Entrega Expressa na Varanda! | Herzrasende Express-Lieferung bis zur Tür! |
| `BTN_START` | 배달 출발! | 配送出发！ | Start Delivery! | В доставку! | Iniciar Entrega! | Lieferung starten! |
| `BTN_SELECT` | 스테이지 선택 | 选择关卡 | Stage Select | Выбор уровня | Selecionar Fase | Levelauswahl |
| `BTN_HELP` | 도움말 | 帮助指南 | How to Play | Помощь | Ajuda | Hilfe |
| `BTN_BACK_TITLE` | ◀ 타이틀 | ◀ 返回标题 | ◀ Title | ◀ В меню | ◀ Título | ◀ Titel |
| `BTN_PLAY` | 배달 시작! ▶ | 开始配送！▶ | Deliver! ▶ | Доставить! ▶ | Entregar! ▶ | Los geht's! ▶ |
| `HDR_SELECT` | 스테이지 선택 | 选择关卡 | Stage Select | Выбор уровня | Selecionar Fase | Levelauswahl |
| `HDR_HELP` | 도움말 | 帮助指南 | How to Play | Помощь | Ajuda | Hilfe |
| `HDR_SETTINGS` | 음량 설정 | 音量设置 | Audio Settings | Настройки звука | Config. de Áudio | Audioeinstellungen |
| `LBL_BGM` | BGM 음량 | 背景音乐 | BGM Volume | Музыка (BGM) | Volume BGM | Musik (BGM) |
| `LBL_SFX` | 효과음 SFX | 音效 SFX | SFX Volume | Эффекты (SFX) | Efeitos (SFX) | Effekte (SFX) |
| `BTN_CLOSE_ESC` | 닫기 [ESC] | 关闭 [ESC] | Close [ESC] | Закрыть [ESC] | Fechar [ESC] | Schließen [ESC] |
| `BTN_VOL_SHORT` | 음량 B%d%% · S%d%% | 音量 B%d%% · S%d%% | Vol B%d%% · S%d%% | Звук B%d%% · S%d%% | Vol B%d%% · S%d%% | Ton B%d%% · S%d%% |
| `BTN_SKIN_PREFIX` | 스킨: %s | 涂装：%s | Skin: %s | Скин: %s | Skin: %s | Skin: %s |
| `SKIN_0` | 레드 | 经典红 | Classic Red | Классик | Vermelho | Klassik-Rot |
| `SKIN_1` | 민트소다 | 薄荷苏打 | Mint Soda | Мятная сода | Soda Menta | Minz-Soda |
| `SKIN_2` | 골드 | 尊贵金 | Luxury Gold | Золотой | Dourado | Luxus-Gold |
| `SKIN_3` | 네온밤 | 霓虹夜 | Neon Night | Неон-ночь | Noite Neon | Neon-Nacht |
| `LBL_LOCKED` | LOCKED | 未解锁 | LOCKED | ЗАКРЫТО | BLOQUEADO | GESPERRT |
| `LBL_UNLOCK_REQ` | %02d 클리어 후 잠금 해제 | 通关 %02d 后解锁 | Clear %02d to unlock | Пройдите %02d для открытия | Conclua %02d para liberar | Schließe %02d zum Freischalten ab |
| `LBL_NO_RECORD` | 기록 없음 | 暂无记录 | No Record | Нет рекорда | Sem recorde | Kein Rekord |
| `LBL_POINTS_UNIT` | %s점 | %s分 | %s pts | %s очк. | %s pts | %s Pkt. |
| `LBL_BEST_SCORE` | 최고 기록 | 最高分 | Best Score | Рекорд | Melhor Pontuação | Bestpunktzahl |
| `LBL_TIP_HEADER` | 공략 TIP | 通关提示 | Stage Tip | Совет | Dica da Fase | Level-Tipp |
| `LBL_CLOCKS_INFO` | 회중시계 %d개 · 최대 %d초 | 怀表 %d 个 · 最长 %d 秒 | %d Watches · Max %ds | Часов: %d · Макс. %dс | %d Relógios · Máx. %ds | %d Uhren · Max. %ds |
| `LBL_BURST_SUM` | ★ %d/%d · 폭발 %d/%d | ★ %d/%d · 爆破 %d/%d | ★ %d/%d · Burst %d/%d | ★ %d/%d · Взрыв %d/%d | ★ %d/%d · Explosão %d/%d | ★ %d/%d · Sprengung %d/%d |
| `BADGE_NORM_OK` | 일반 OK | 普通 OK | Normal OK | Обычн. OK | Normal OK | Normal OK |
| `BADGE_NORM` | 일반 | 普通 | Normal | Обычн. | Normal | Normal |
| `BADGE_BURST_OK` | 폭발 OK | 爆破 OK | Burst OK | Взрыв OK | Explosão OK | Spreng. OK |
| `BADGE_BURST` | 폭발 | 爆破 | Burst | Взрыв | Explosão | Spreng. |
| `PILL_NORM_DONE` | 일반 배달 완료! | 普通配送完成！ | Normal Clear! | Обычная доставка! | Entrega Normal OK! | Normale Lieferung OK! |
| `PILL_NORM_TODO` | 일반 배달 미달성 | 普通配送未达成 | Normal Incomplete | Обычная не пройдена | Entrega Normal Pend. | Normal noch offen |
| `PILL_BURST_DONE` | 폭발 지름길 완료! | 爆破捷径完成！ | Burst Clear! | Взрывной прорыв! | Atalho Explosivo OK! | Spreng-Abkürzung OK! |
| `PILL_BURST_TODO` | 폭발 지름길 도전! | 挑战爆破捷径！ | Try Burst Clear! | Попробуй взрывом! | Tente na Explosão! | Spreng-Lauf versuchen! |
| `FOOT_SELECT` | Q / E 월드 전환 · 1성 성공 2성 1,100점 3성 1,400점 | Q/E 切换世界 · 1星通关 2星1,100分 3星1,400分 | Q / E Switch World · ★ Clear ★★ 1,100 ★★★ 1,400 | Q / E Мир · ★ Финиш ★★ 1 100 ★★★ 1 400 | Q / E Mundo · ★ Concluir ★★ 1.100 ★★★ 1.400 | Q / E Welt · ★ Ziel ★★ 1.100 ★★★ 1.400 |

---

### 2.2 월드 이름 (5개)

| World | 한국어 (이름 / 탭) | 简体中文 | English | Русский | Português-BR | Deutsch |
| :---: | :--- | :--- | :--- | :--- | :--- | :--- |
| **W1** | 도시 낮 / W1 도시 | 晴空都市 / W1 都市 | Sunny City / W1 City | Солнечный город / W1 Город | Cidade Ensolarada / W1 Cidade | Sonnige Stadt / W1 Stadt |
| **W2** | 숲과 호수 / W2 숲·호수 | 森林湖畔 / W2 湖畔 | Forest Lake / W2 Lake | Лесное озеро / W2 Озеро | Lago na Floresta / W2 Lago | Waldsee / W2 See |
| **W3** | 사막 석양 / W3 사막 | 落日沙漠 / W3 沙漠 | Sunset Desert / W3 Desert | Пустыня на закате / W3 Пустыня | Deserto ao Poente / W3 Deserto | Abendwüste / W3 Wüste |
| **W4** | 네온 밤도시 / W4 네온 밤 | 霓虹夜城 / W4 霓虹 | Neon Night City / W4 Neon | Неоновая ночь / W4 Неон | Cidade Neon / W4 Neon | Neon-Nachtstadt / W4 Neon |
| **W5** | 구름 공장 / W5 구름 | 云端工厂 / W5 云端 | Sky Cloud Factory / W5 Sky | Облачный завод / W5 Небо | Fábrica nas Nuvens / W5 Céu | Wolkenfabrik / W5 Wolken |

---

### 2.3 인게임 HUD · 결과 화면 · 실패 사유 · 전환 스탬프

| Key | 한국어 (원문) | 简体中文 (zh-CN) | English (en-US) | Русский (ru-RU) | Português-BR (pt-BR) | Deutsch (de-DE) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `HUD_PRACTICE` | 연습 코스 | 练习赛道 | Practice Course | Тренировка | Pista de Treino | Übungskurs |
| `HUD_UNLIMITED` | 무제한 | 无限制 | UNLIMITED | БЕЗ ЛИМИТА | ILIMITADO | UNBEGRENZT |
| `HUD_DONT_GIVE_UP` | Don't give up! | 别放弃！ | Don't give up! | Не сдавайся! | Não desista! | Gib nicht auf! |
| `HUD_SLOW_TITLE` | 슬로우 모션 | 慢动作 | Slow Motion | Замедление | Câmera Lenta | Zeitlupe |
| `HUD_SLOW_ACTIVE` | ▶ 0.25배속 발동 중! | ▶ 0.25倍速激活中！ | ▶ 0.25x Active! | ▶ 0.25x активно! | ▶ 0.25x Ativo! | ▶ 0,25× Aktiv! |
| `HUD_SLOW_IDLE` | 누르는 동안 시간 감속 | 按住减速时间 | Hold to slow time | Удерживай для замедления | Segure para desacelerar | Halten für Zeitlupe |
| `HUD_PORCH_R` | 현관 ▶▶ | 玄关 ▶▶ | PORCH ▶▶ | ПОРОГ ▶▶ | PORTA ▶▶ | TÜR ▶▶ |
| `HUD_PORCH_L` | ◀◀ 현관 | ◀◀ 玄关 | ◀◀ PORCH | ◀◀ ПОРОГ | ◀◀ PORTA | ◀◀ TÜR |
| `HUD_TAB_EXIT` | Tab 떼면 돌아가기 | 松开 Tab 返回 | Release Tab to return | Отпусти Tab для возврата | Solte Tab para voltar | Tab loslassen zum Zurückkehren |
| `FAIL_FALL` | 코스 이탈 | 掉出赛道 | Out of Bounds | Вылет с трассы | Fora da Pista | Strecke verlassen |
| `FAIL_REST` | 폭발 후 정지 | 爆炸后停稳 | Stopped After Blast | Остановка после взрыва | Parou Após a Explosão | Nach Explosion gestoppt |
| `FAIL_TIMEOUT` | 폭발 후 5초 경과 | 爆炸后超过5秒 | 5s Expired After Blast | Прошло 5 сек после взрыва | 5s Expirados Após Explosão | 5 Sek. nach Explosion abgelaufen |
| `FAIL_DEFAULT` | 배달 실패 | 配送失败 | Delivery Failed | Доставка провалена | Entrega Falhou | Lieferung fehlgeschlagen |
| `FAIL_REASON_TAG` | 사유 : | 原因： | Reason: | Причина: | Motivo: | Grund: |
| `FAIL_RETRY_BAR` | 잠시 후 다시 도전! [R 즉시 재시작] | 即将重试！[按 R 立即重来] | Retrying soon! [R Instant Retry] | Скоро повтор! [R — сразу] | Tentando de novo! [R Reiniciar] | Gleich noch mal! [R Sofort neu] |
| `RES_SCORE` | 점수 | 得分 | SCORE | СЧЁТ | PONTOS | PUNKTE |
| `RES_STAGE_CLEAR` | STAGE %02d 클리어! | STAGE %02d 通关！ | STAGE %02d CLEAR! | УРОВЕНЬ %02d ПРОЙДЕН! | FASE %02d CONCLUÍDA! | LEVEL %02d GESCHAFFT! |
| `RES_PRACTICE_CLEAR` | 연습 코스 클리어! | 练习赛道通关！ | Practice Clear! | Тренировка пройдена! | Treino Concluído! | Übung geschafft! |
| `RES_PERFECT` | 퍼펙트 딜리버리 | 完美配送 | Perfect Delivery | Идеальная доставка | Entrega Perfeita | Perfekte Lieferung |
| `RES_BURST_DELIV` | 대폭발 딜리버리 | 大爆炸配送 | Mega-Blast Delivery | Взрывная доставка | Entrega Explosiva | Explosions-Lieferung |
| `RES_TIME_ELAPSED` | %.1f초 만에 도달 | %.1f秒送达 | Arrived in %.1fs | Прибытие за %.1fс | Chegou em %.1fs | Angekommen in %.1fs |
| `RES_TIME_PRAC` | 시간 기록 (연습) | 时间记录（练习） | Time Record (Practice) | Время (тренировка) | Tempo (Treino) | Zeit (Übung) |
| `RES_FLIPS` | 아크로바틱 %d회 | 空中翻腾 %d 次 | Acrobatics ×%d | Сальто ×%d | Acrobacias ×%d | Saltos ×%d |
| `RES_FAST` | 고속 돌파 %.1fm/s | 高速冲线 %.1fm/s | High-Speed %.1fm/s | Скорость %.1fм/с | Alta Velocidade %.1fm/s | Highspeed %.1fm/s |
| `RES_TOTAL` | 총점 : | 总分： | TOTAL: | ИТОГО: | TOTAL: | GESAMT: |
| `RES_RETRY` | 다시하기 | 再来一次 | Retry | Повтор | Repetir | Nochmal |
| `RES_KEY_R` | R 키 | R 键 | R Key | Клавиша R | Tecla R | Taste R |
| `RES_NEXT_1` | 다음 | 下一关 | Next | Следующий | Próxima | Nächstes |
| `RES_NEXT_2` | 스테이지 | 关卡 | Stage | уровень | Fase | Level |
| `RES_RESTART_1` | 처음부터 | 从头开始 | From Start | Сначала | Do Início | Von vorn |
| `RES_RESTART_2` | 다시 배달 | 再次配送 | Deliver Again | Снова в путь | Entregar Novamente | Erneut liefern |
| `RES_ESC_SELECT` | ESC 코스 선택 | ESC 选择关卡 | ESC Stage Select | ESC Выбор уровня | ESC Selecionar Fase | ESC Levelauswahl |
| `RES_NEW_RECORD` | NEW RECORD! | 新纪录！ | NEW RECORD! | НОВЫЙ РЕКОРД! | NOVO RECORDE! | NEUER REKORD! |
| `RES_NEW_NORM` | 일반 배지 획득! | 获得普通徽章！ | Normal Badge! | Значок обычной! | Emblema Normal! | Normal-Abzeichen! |
| `RES_NEW_BURST` | 폭발 배지 획득! | 获得爆破徽章！ | Burst Badge! | Значок взрыва! | Emblema Explosivo! | Spreng-Abzeichen! |
| `RES_GRAND_CLEAR` | GRAND CLEAR! 전 30코스 완주! | 完美通关！全30关制霸！ | GRAND CLEAR! All 30 Courses! | ГРАНД-ФИНИШ! Все 30 уровней! | GRAND CLEAR! Todas as 30 Fases! | GRAND CLEAR! Alle 30 Level! |
| `RES_STATS` | 배달 %d회 · 공중제비 %d회 · 폭발 %d회 · R %d회 | 配送%d次 · 翻腾%d次 · 爆炸%d次 · 重试%d次 | %d Clears · %d Flips · %d Blasts · %d Retries | Доставок: %d · Сальто: %d · Взрывов: %d · R: %d | %d Entregas · %d Saltos · %d Explosões · %d R | %d Lieferungen · %d Saltos · %d Expl. · %d R |

---

### 2.4 전 30스테이지 제목 & 공략 힌트 (`StageData.h`)

| ST | 한국어 제목 | 简体中文 (zh-CN) | English (en-US) | Русский (ru-RU) | Português-BR (pt-BR) | Deutsch (de-DE) |
| :-: | :--- | :--- | :--- | :--- | :--- | :--- |
| **01** | 첫 배달, 앞마당 횡단보도 | 初次配送：门前斑马线 | First Delivery: Front Crosswalk | Первая доставка: зебра у дома | Primeira Entrega: Faixa de Pedestres | Erste Lieferung: Zebrastreifen |
| **02** | 골목 코너 당구샷 | 小巷拐角台球反弹 | Alley Corner Bank Shot | Рикошет в переулке | Tabela na Esquina do Beco | Gassen-Eck-Billardschuss |
| **03** | 자판기 우편함 | 贩卖机投递口 | Vending Machine Mail Slot | Почтовый слот для автомата | Caixa de Correio da Máquina | Automaten-Briefschlitz |
| **04** | 옥상 택배 3단 계단 | 天台快递三连阶梯 | Rooftop Three-Step Express | Крыши: три ступени доставки | Escadaria de Telhados (3 Degraus) | Dach-Express: 3 Stufen |
| **05** | 옥상 점프패드 릴레이 | 天台弹跳垫接力 | Rooftop Jump-Pad Relay | Эстафета батутов на крышах | Revezamento de Trampolim no Telhado | Dach-Sprungpad-Staffel |
| **06** | 도심 특급 익스프레스 | 都市特快专递 | Downtown Express Finale | Городской экспресс | Expresso do Centro | Innenstadt-Express |
| **07** | 호수 징검다리 | 湖面跳石桥 | Lake Stepping Stones | Озёрные кочки | Pedras no Lago | See-Trittsteine |
| **08** | 미끄러운 얼음 부두 | 湿滑冰面码头 | Slippery Ice Pier | Скользкий ледяной пирс | Píer de Gelo Escorregadio | Rutschiger Eispier |
| **09** | 통나무 절벽 갈림길 | 原木悬崖岔路口 | Log Cliff Fork | Развилка у бревенчатого утёса | Bifurcação do Penhasco de Troncos | Holzstamm-Klippen-Gabelung |
| **10** | 흔들리는 호수 뗏목 | 摇摆湖上木筏 | Swaying Lake Rafts | Качающиеся озёрные плоты | Jangadas Balançantes do Lago | Schaukelnde Seeflöße |
| **11** | 부서지는 낡은 잔교 | 易碎老旧栈桥 | Crumbling Old Pier | Ветхий рушащийся мост | Píer Velho Desmoronando | Bröckelnder Alter Steg |
| **12** | 알프스 호수 대횡단 | 阿尔卑斯湖大横渡 | Alpine Lake Grand Crossing | Большой переход через альпийское озеро | Grande Travessia do Lago Alpino | Große Alpensee-Überquerung |
| **13** | 선인장 협곡 핀볼 | 仙人掌峡谷弹珠台 | Cactus Canyon Pinball | Пинбол в каньоне кактусов | Pinball no Cânion dos Cactos | Kaktus-Canyon-Flipper |
| **14** | 메사 관문과 붉은 창문 | 台地石门与红岩窄窗 | Mesa Arch & Red Window | Арка месы и красное окно | Arco da Mesa e Janela Vermelha | Mesa-Tor & Rotes Fenster |
| **15** | 선셋 익스프레스 | 落日特快专线 | Sunset Express | Закатный экспресс | Expresso do Pôr do Sol | Sonnenuntergangs-Express |
| **16** | 열기류 협곡 글라이더 | 热气流峡谷滑翔 | Thermal Canyon Glider | Планер в каньоне потоков | Planador no Cânion Térmico | Thermik-Canyon-Gleiter |
| **17** | 모래폭풍 핀볼 캐니언 | 沙暴弹珠峡谷 | Sandstorm Pinball Canyon | Песчаный пинбол-каньон | Cânion Pinball de Areia | Sandsturm-Flipper-Canyon |
| **18** | 황혼의 사막 대횡단 | 黄昏沙漠大横跨 | Twilight Desert Crossing | Сумеречный марш по пустыне | Travessia do Deserto Crepuscular | Große Dämmerwüsten-Passage |
| **19** | 네온 유리벽 돌파 | 霓虹玻璃墙突破 | Neon Glass Smash | Прорыв сквозь неоновое стекло | Quebrando o Vidro Neon | Neon-Glaswand-Durchbruch |
| **20** | 심야 빌딩풍 옥상 | 深夜楼风天台 | Midnight Skyscraper Updraft | Ночной ветер небоскрёбов | Corrente de Ar nos Arranha-Céus | Mitternachts-Hochhauswind |
| **21** | 네온 당구 아케이드 | 霓虹台球街机厅 | Neon Pinball Arcade | Неоновая пинбол-аркада | Fliperama Pinball Neon | Neon-Flipper-Arcade |
| **22** | 야간 물류 셔틀 라인 | 夜间物流穿梭线 | Night Logistics Shuttle | Ночной логистический шаттл | Linha de Carga Noturna | Nacht-Logistik-Shuttle |
| **23** | 마천루 더블 슬롯 | 摩天楼双重窄槽 | Skyscraper Double Slot | Двойной слот небоскрёба | Fenda Dupla nos Arranha-Céus | Wolkenkratzer-Doppelschlitz |
| **24** | 미드나잇 네온 피날레 | 午夜霓虹终章 | Midnight Neon Finale | Полуночный неоновый финал | Grande Final Neon da Meia-Noite | Mitternachts-Neon-Finale |
| **25** | 구름 위 스프링 타워 | 云端弹簧高塔 | Cloud Spring Tower | Облачная пружинная башня | Torre de Molas nas Nuvens | Wolken-Sprungturm |
| **26** | 하늘 뗏목 아크로바틱 | 天空木筏特技秀 | Sky Raft Acrobatics | Акробатика на небесных плотах | Acrobacia nas Jangadas do Céu | Himmelsfloß-Akrobatik |
| **27** | 구름 바늘구멍 릴레이 | 云端针眼接力赛 | Cloud Needle Relay | Облачная эстафета игольного ушка | Revezamento Buraco de Agulha no Céu | Wolken-Nadelöhr-Staffel |
| **28** | 하늘 핀볼 슬라이드 | 天空弹珠滑道 | Sky Pinball Slide | Небесный пинбол-слайд | Escorrega Pinball Celeste | Himmels-Flipper-Rutsche |
| **29** | 천공의 시련 | 天空试炼 | Trial of the Skies | Испытание небес | Provação dos Céus | Prüfung der Lüfte |
| **30** | 궁극의 특급 배달 · 스카이 익스프레스 | 终极特快配送 · 天空特快 | Ultimate Express: Sky Finale | Финальная доставка: Небесный экспресс | Entrega Suprema: Expresso Celeste | Ultimativer Express: Himmels-Finale |

#### 30스테이지 공략 힌트 (`Hint`)
| ST | 한국어 (원문) | 简体中文 (zh-CN) | English (en-US) | Русский (ru-RU) | Português-BR (pt-BR) | Deutsch (de-DE) |
| :-: | :--- | :--- | :--- | :--- | :--- | :--- |
| **01** | 낮은 가드를 넘으세요 · 풀 충전 후 앞으로 약 30° | 跃过低护栏 · 蓄满力后向前倾约30° | Clear the low barrier · Full charge, lean ~30° forward | Перепрыгни барьер · Полный заряд и наклон ~30° вперёд | Passe pela barreira baixa · Carga total, incline ~30° à frente | Überspringe die Schranke · Voll laden, ~30° nach vorn lehnen |
| **02** | 오른쪽 골목으로 꺾거나 사선 담장에 튕기세요 | 右转进小巷，或撞击斜墙反弹进门 | Turn down the right alley or bank off the angled wall | Сверни в переулок справа или сделай рикошет от стены | Vire no beco à direita ou tabele na parede diagonal | Biege rechts ab oder pralle an der schrägen Wand ab |
| **03** | 왼쪽 골목으로 우회하거나 폭발로 금빛 창문을 통과하세요 | 从左巷绕行，或引爆穿过金色窄窗 | Detour left around the wall, or blast through the gold slot | Обойди слева или пролети взрывом в золотое окно | Contorne pela esquerda ou exploda pela janela dourada | Umgehe links oder spreng dich durch das goldene Fenster |
| **04** | 옥상 세 곳을 밟고 올라가세요 · 두 번째는 오른쪽 | 踩过三座天台登顶 · 第二座在右侧 | Climb all three rooftops · The second is to the right | Поднимись по трём крышам · Вторая — справа | Suba pelos três telhados · O segundo fica à direita | Erklimme drei Dächer · Das zweite liegt rechts |
| **05** | 민트 스프링 패드에 닿으면 자동으로 높이 튀어 오릅니다! | 触碰薄荷弹跳垫即可自动高高弹起！ | Touch the mint spring pad to catapult high automatically! | Коснись мятного батута — тебя подбросит автоматически! | Toque no trampolim menta para ser lançado automaticamente! | Berühre das Minz-Sprungpad für den automatischen Katapult-Start! |
| **06** | 옥상 점프패드로 뛰어오르거나 우편함 폭발 지름길을 노리세요 | 借天台弹跳垫飞跃，或瞄准爆破捷径 | Ride the rooftop jump pad or hunt for a blast shortcut | Взлетай с батута на крыше или ищи взрывной срез | Use o trampolim do telhado ou arrisque um atalho explosivo | Nutze das Dach-Sprungpad oder suche eine Spreng-Abkürzung |
| **07** | 좁은 돌다리와 넓은 왼쪽 목교 중 하나를 고르세요 | 选择狭窄石墩或左侧宽阔木桥 | Pick between narrow stepping stones or the wide left piers | Выбери узкие камни или широкие мостки слева | Escolha entre as pedras estreitas ou os píeres largos à esquerda | Wähle enge Trittsteine oder den breiten Holzsteg links |
| **08** | 얼음 위에서 미끄러져 끝의 나무 띠에서 발사하세요 | 在冰面滑行，踩住末端木制制动带起跳 | Slide across the ice and launch from the wooden grip strip | Скользи по льду и прыгай с деревянной полосы в конце | Deslize no gelo e salte da faixa de madeira no final | Rutsche übers Eis und starte vom Holz-Bremsstreifen am Ende |
| **09** | 오른쪽 절벽으로 직행하거나 왼쪽 경사로를 타세요 | 直登右侧悬崖，或走左侧原木斜坡 | Climb straight to the right bluff or ride the left log ramp | Иди прямо на правый утёс или по левому трамплину | Suba direto ao penhasco à direita ou use a rampa à esquerda | Direkt zur rechten Klippe oder über die linke Holzrampe |
| **10** | 좌우로 오가는 뗏목의 리듬에 맞춰 건너세요! | 踩准左右摇摆木筏的节奏渡湖！ | Time your hops to the swaying rafts' rhythm! | Лови ритм качающихся влево-вправо плотов! | Acompanhe o ritmo das jangadas que vão e vêm! | Passe dich dem Takt der schaukelnden Flöße an! |
| **11** | 금 간 발판은 밟으면 0.7초 뒤 무너집니다! 빠르게 충전! | 裂纹跳板踩上后很快会崩塌！迅速蓄力！ | Cracked pads collapse shortly after landing! Charge fast! | Трещиноватые плиты рушатся после касания! Заряжай быстрее! | Tábuas rachadas desabam ao pisar! Carregue rápido! | Rissige Platten brechen kurz nach dem Betreten ein! Schnell laden! |
| **12** | 얼음 부두 · 이동 뗏목 · 붕괴 잔교를 한 번에 주파하세요 | 一口气征服冰面码头、移动木筏与崩塌栈桥 | Conquer ice, moving raft, and crumble pier in one run | Пройди лёд, движущийся плот и хрупкий пирс за один заход | Domine gelo, jangada móvel e píer frágil de uma vez só | Meistere Eis, Floß und bröckelnden Steg in einem Lauf |
| **13** | 첫 발판에서 왼쪽으로 꺾어 맞은편 메사로 건너세요 | 在第一块台地左转跳向对面台地 | Turn left from the first mesa to reach the opposite ledge | Сверни налево с первой месы на противоположный уступ | Vire à esquerda na primeira mesa rumo ao platô oposto | Biege auf der ersten Mesa links ab zur gegenüberliegenden Platte |
| **14** | 낮은 아치 아래로 길게 점프한 뒤 오른쪽으로 우회하세요 | 低空远跳穿过石拱，再从右侧绕行 | Jump low under the arch, then detour around the right | Прыгни низко под аркой, затем обойди справа | Salte baixo sob o arco e depois contorne pela direita | Springe flach unter dem Bogen durch und umgehe dann rechts |
| **15** | 소금 평원 다음은 왼쪽 왕관 바위 · 금빛 틈은 폭발 지름길 | 盐滩后跳向左方冠岩 · 金色窄缝是爆破捷径 | Left crown mesa after the salt flat · Gold slot is a blast shortcut | После солончака — на левую скалу · Золотая щель для взрыва | Após o salar, pedra à esquerda · Fenda dourada é atalho explosivo | Nach der Salzebene links auf den Felsen · Goldschlitz zum Sprengen |
| **16** | 상승 기류를 타면 공중에서도 높이 떠오릅니다! 폭발 활강도 가능! | 乘上升气流可在空中高飞！爆炸后也能滑翔！ | Ride the updraft to soar mid-air! Works during blast flight too! | Восходящий поток поднимет в воздухе! Работает и при взрыве! | Pegue a corrente ascendente para planar alto! Funciona até na explosão! | Nutze den Aufwind für Flughöhe! Funktioniert auch im Sprengflug! |
| **17** | 이동 메사와 열기류를 타고 사암 범퍼 사이를 누비세요 | 借移动台地与热气流穿梭于砂岩弹板之间 | Weave between sandstone bumpers using moving mesas & updrafts | Лавируй между бамперами на движущейся месе и потоках | Navegue entre para-choques usando mesas móveis e correntes de ar | Nutze bewegliche Mesas und Aufwinde zwischen den Flipper-Wänden |
| **18** | 소금 평원 · 붕괴 발판 · 열기류로 이어지는 사막 최종 관문! | 盐滩、崩塌板与热气流交织的沙漠终极考验！ | Salt flats, crumble pads & updrafts — the desert finale! | Солончак, хрупкая плита и поток — финал пустыни! | Salar, tábua frágil e corrente de ar: a prova final do deserto! | Salzebene, Bröckelplatte & Aufwind — das Wüsten-Finale! |
| **19** | 금 간 강화유리는 고속 점프(6m/s↑)나 폭발로 부수고 통과하세요! | 裂纹钢化玻璃可用高速跳跃或爆炸直接撞碎！ | Smash cracked glass with a fast jump or blast straight through! | Пробивай треснувшее стекло быстрым прыжком или взрывом! | Quebre o vidro rachado com salto veloz ou na explosão! | Durchbrich gerissenes Glas mit schnellem Sprung oder Explosion! |
| **20** | 점프패드와 빌딩 상승풍을 타고 야간 마천루를 질주하세요 | 借弹跳垫与楼间上升风飞驰于午夜摩天楼 | Soar across midnight skyscrapers with jump pads & updrafts | Лети по ночным небоскрёбам на батутах и ветре | Dispare pelos arranha-céus com trampolim e vento ascendente | Rase mit Sprungpad und Aufwind über die Nacht-Hochhäuser |
| **21** | 네온 핀볼 벽에 튕기며 유리 칸막이를 통쾌하게 깨부수세요 | 撞击霓虹弹珠墙反弹，畅快撞碎玻璃隔断 | Bounce off neon bumpers and smash straight through the glass | Рикошеть от неоновых стен и сноси стеклянную преграду | Rebata nas paredes neon e estilhace o vidro no caminho | Pralle an Neon-Bumpern ab und zerschmettere die Glaswand |
| **22** | 미끄러운 유리 덱에서 셔틀과 붕괴 발판으로 갈아타세요 | 从湿滑冰面换乘穿梭平台与崩塌跳板 | Transfer from the slick deck onto shuttle & crumble pads | Перепрыгни со льда на шаттл и хрупкую платформу | Passe do piso liso para o vagão móvel e a tábua frágil | Wechsle vom Eisdeck auf Shuttle-Plattform und Bröckelpad |
| **23** | 좌우 외곽 루트로 우회하거나 금빛 창문과 유리를 정면 돌파! | 绕行外侧路线，或正面爆破玻璃与金色窄窗！ | Take the outer flanks, or blast straight through glass & slot! | Обойди по флангам или прорвись сквозь стекло и слот! | Contorne pelas laterais ou atravesse vidro e janela de frente! | Umgehe über die Flanken oder brich frontal durch Glas & Schlitz! |
| **24** | 셔틀 · 붕괴 발판 · 점프패드 · 강화유리를 총동원한 야간 보스! | 穿梭台、崩塌板、弹跳垫与玻璃墙齐聚的午夜Boss！ | Shuttle, crumble, jump pad & glass — the midnight boss! | Шаттл, обвал, батут и стекло — босс ночного города! | Vagão, tábua frágil, trampolim e vidro: o chefe da noite! | Shuttle, Bröckelpad, Sprungpad & Glas — der Mitternachts-Boss! |
| **25** | 연속 점프패드와 상승풍으로 구름 꼭대기까지 치솟으세요! | 连续弹跳垫助你直冲云霄最高处！ | Chain jump pads to rocket all the way to the cloud summit! | Цепочка батутов поднимет тебя к вершине облаков! | Encadeie trampolins para subir até o topo das nuvens! | Kette Sprungpads aneinander bis zum Wolkengipfel! |
| **26** | 구름 사이 이동 덱과 붕괴 발판! 공중제비 보너스를 노려보세요 | 云间移动台与崩塌板！顺便秀个空中翻腾加分吧 | Moving decks & crumbling pads in the clouds — go for flips! | Платформы и обвалы в облаках — крути сальто ради бонуса! | Plataformas móveis e frágeis no céu — tente uns saltos mortais! | Bewegliche Decks & Bröckelplatten — hol dir Salto-Bonuspunkte! |
| **27** | 지그재그 구름섬을 건너거나 유리와 바늘구멍을 직선 돌파! | 走之字云岛，或直穿玻璃与气流捷径！ | Hop zigzag cloud islands or smash straight through the glass! | Прыгай по облакам зигзагом или пробивай стекло напрямую! | Cruze as ilhas em zigue-zague ou quebre o vidro em linha reta! | Hüpfe im Zickzack über Wolkeninseln oder direkt durchs Glas! |
| **28** | 구름 빙판에서 90° 꺾어 핀볼 범퍼와 이동 덱을 돌파하세요 | 从云端冰面90°急转，突破弹珠墙与移动台 | Cut 90° off the sky ice into pinball bumpers & moving decks | Резкий поворот на 90° со льда на бамперы и движущуюся палубу | Dobre 90° no gelo celeste rumo aos bumpers e à plataforma móvel | Biege 90° vom Himmelseis ab zu Bumpern und beweglichem Deck |
| **29** | 붕괴 · 이동 · 빙판 · 강화유리가 쉴 틈 없이 이어지는 6단 시련! | 崩塌、移动、冰面与玻璃无缝衔接的6连试炼！ | Crumble, shuttle, ice & glass — a relentless 6-hop trial! | Обвал, шаттл, лёд и стекло — 6 прыжков без передышки! | Frágil, móvel, gelo e vidro: 6 saltos sem descanso! | Bröckelpad, Shuttle, Eis & Glas — eine 6-Sprung-Prüfung! |
| **30** | 모든 기술을 총동원해 구름 끝 종점까지 최후의 배달을 완수하세요! | 倾尽一切技巧，将最后的特快送达云端终点！ | Combine every skill for the ultimate sky delivery finale! | Примени все навыки для финальной небесной доставки! | Use todas as suas habilidades na entrega final nas nuvens! | Nutze alle Fähigkeiten für die ultimative Himmelslieferung! |

---

### 2.5 도움말 3탭 핵심 문구 (`CourierMenuHUD.cpp`)

| Key | 한국어 (원문) | 简体中文 (zh-CN) | English (en-US) | Русский (ru-RU) | Português-BR (pt-BR) | Deutsch (de-DE) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `HELP_TAB0` | 1. 기본 조작 | 1. 基础操作 | 1. Controls | 1. Управление | 1. Controles | 1. Steuerung |
| `HELP_TAB1` | 2. 오브젝트 | 2. 场景机关 | 2. Objects | 2. Объекты | 2. Objetos | 2. Objekte |
| `HELP_TAB2` | 3. 점수 · 팁 | 3. 计分与技巧 | 3. Scoring & Tips | 3. Очки и советы | 3. Pontos e Dicas | 3. Punkte & Tipps |
| `HELP_WS` | 앞뒤 기울이기 · 공중제비 | 前后倾斜 · 空中翻腾 | Pitch Lean · Somersault | Наклон вперёд/назад · Сальто | Inclinar · Salto Mortal | Vor/Zurück lehnen · Salto |
| `HELP_AD` | 좌우 방향 회전 | 左右转向 | Turn Left / Right | Поворот влево/вправо | Girar Esquerda / Direita | Links / Rechts drehen |
| `HELP_SPACE` | 점프 충전 & 발사 | 跳跃蓄力与发射 | Charge & Launch Jump | Зарядка и прыжок | Carregar e Saltar | Sprung laden & starten |
| `HELP_SHIFT` | 슬로우 모션 · 0.25배속 | 慢动作 · 0.25倍速 | Slow Motion · 0.25× | Замедление · 0.25× | Câmera Lenta · 0.25× | Zeitlupe · 0,25× |
| `HELP_UTIL_TAB` | 누르는 동안 전체 코스 지도 보기 | 按住查看全赛道俯视图 | Hold to view full course map | Удерживай для обзора карты | Segure para ver o mapa geral | Halten für Strecken-Übersicht |
| `HELP_UTIL_R` | 현재 코스 다시 시작 | 重新开始当前赛道 | Restart current course | Рестарт уровня | Reiniciar fase atual | Aktuelles Level neu starten |
| `HELP_UTIL_ENT` | 성공 후 다음 코스 이동 · Space로 연출 건너뛰기 | 通关后进入下关 · Space跳过演出 | Next stage on clear · Space skips result | Далее после победы · Space — пропуск | Próxima fase · Space pula animação | Nächstes Level · Space überspringt |
| `HELP_UTIL_ESC` | 메뉴 / 스테이지 선택으로 돌아가기 | 返回菜单 / 关卡选择 | Back to Menu / Stage Select | В меню / выбор уровня | Voltar ao Menu / Fases | Zurück zu Menü / Levelauswahl |
| `OBJ_0` | 민트색 현관 (배달 목표) | 薄荷玄关（配送目标） | Mint Porch (Delivery Goal) | Мятный порог (Цель) | Varanda Menta (Meta) | Minz-Veranda (Ziel) |
| `OBJ_1` | 비눗방울 회중시계 (+2초 연장) | 泡泡怀表（+2秒延时） | Bubble Watch (+2s Time) | Часы в пузыре (+2 сек) | Relógio Bolha (+2s) | Seifenblasen-Uhr (+2 Sek.) |
| `OBJ_2` | 가드 · 선인장 · 붕괴 (위험 장애물) | 护栏·仙人掌·崩塌板（危险） | Guard · Cactus · Crumble | Барьер · Кактус · Обвал | Barreira · Cacto · Frágil | Schranke · Kaktus · Bröckelpad |
| `OBJ_3` | 반발 벽 · 점프패드 (탄성 기믹) | 反弹墙·弹跳垫（弹性机关） | Rebound Wall · Jump Pad | Бампер · Батут | Rebatedor · Trampolim | Prallwand · Sprungpad |
| `OBJ_4` | 얼음 · 이동 덱 (특수 지형) | 冰面·移动台（特殊地形） | Ice · Moving Deck | Лёд · Подвижный плот | Gelo · Plataforma Móvel | Eis · Bewegliches Deck |
| `OBJ_5` | 좁은 창문 · 강화유리 (비밀 지름길) | 窄窗·钢化玻璃（隐藏捷径） | Narrow Slot · Break Glass | Узкое окно · Стекло | Fenda Estreita · Vidro | Schmaler Schlitz · Glas |

---

### 2.6 킹받는 팁 30종 (`Docs/SpringDrop_Tips.txt`) — 블랙 코미디 톤 살린 현지화

| # | 한국어 (원문) | 简体中文 (zh-CN) | English (en-US) | Русский (ru-RU) | Português-BR (pt-BR) | Deutsch (de-DE) |
| :-: | :--- | :--- | :--- | :--- | :--- | :--- |
| **01** | 잘 조준하고, 잘 뛰세요! | 瞄准点，跳好点！ | Just aim well and jump well! | Просто целься хорошо и прыгай хорошо! | Mire bem e pule bem! Simples assim! | Einfach gut zielen und gut springen! |
| **02** | 현관에 닿으면 배달에 성공합니다. 못 닿으면 실패합니다. | 碰到玄关就配送成功，碰不到就失败。 | Touch the porch to succeed. Miss it to fail. | Коснёшься порога — успех. Не коснёшься — провал. | Tocou na varanda, ganhou. Não tocou, perdeu. | Berührst du die Tür, gewinnst du. Verfehlst du sie, verlierst du. |
| **03** | 추락하지 않으려면 바닥 위로 착지하세요. | 不想坠落的话，请降落在地板上。 | To avoid falling, try landing on the floor. | Чтобы не упасть, приземляйся на пол. | Para não cair no abismo, aterrisse no chão. | Um nicht abzustürzen, lande einfach auf dem Boden. |
| **04** | 폭발하기 전에 들어가면 폭발하지 않습니다. | 在爆炸前冲进去，就不会爆炸了。 | Reach the door before you explode, and you won't explode. | Успеешь до взрыва — не взорвёшься. | Se entrar antes de explodir, você não explode. | Kommst du vor der Explosion an, explodierst du nicht. |
| **05** | 공중의 회중시계를 먹으면 2초 늘어납니다. 못 먹으면 안 늘어납니다. | 吃到空中怀表加2秒，吃不到就不加。 | Grab a watch for +2 seconds. Miss it for +0 seconds. | Поймаешь часы — плюс 2 секунды. Промахнёшься — ноль. | Pegou o relógio, ganha +2s. Errou, não ganha nada. | Fängst du die Uhr, gibt's +2 Sek. Verfehlst du sie, eben nicht. |
| **06** | 저기 민트색 현관 보이시죠? 그냥 저기로 들어가시면 됩니다. | 看见那边薄荷色玄关了吗？直接进去就行。 | See that mint porch over there? Just go in there. | Видишь мятный порог? Вот просто залетай туда. | Tá vendo a varanda menta ali? É só entrar lá. | Siehst du die minzgrüne Tür dort? Geh einfach rein. |
| **07** | 방금 넘어진 건 물리 엔진 탓이 아닙니다. | 刚才摔倒可不是物理引擎的锅。 | That tumble just now wasn't the physics engine's fault. | Ты упал не из-за физического движка. | Esse tombo agora não foi culpa do motor de física. | Dieser Sturz lag nicht an der Physik-Engine. |
| **08** | 키보드 탓을 하기 전에 먼저 본인 손가락을 의심해 보세요. | 怪键盘之前，先怀疑一下自己的手指吧。 | Before blaming your keyboard, try questioning your fingers. | Прежде чем винить клавиатуру, проверь свои пальцы. | Antes de culpar o teclado, desconfie dos seus dedos. | Bevor du die Tastatur beschuldigst, prüfe deine Finger. |
| **09** | 이 게임은 중력이 절반입니다. 지구였으면 두 배로 못 했을 겁니다. | 这游戏重力只有地球一半，在地球上你还得菜一倍。 | Gravity here is half Earth's. You'd be twice as bad on Earth. | Здесь гравитация вполовину ниже. На Земле ты бы падал вдвое чаще. | A gravidade aqui é metade da Terra. Na Terra você erraria o dobro. | Hier herrscht halbe Schwerkraft. Auf der Erde wärst du doppelt so schlecht. |
| **10** | 혹시 마우스를 움직이고 계셨나요? 이 게임은 마우스를 안 씁니다. | 你刚才在晃鼠标吗？这游戏压根不用鼠标。 | Were you moving your mouse? This game doesn't use the mouse. | Ты сейчас двигал мышкой? В этой игре мышь не нужна. | Você mexeu o mouse agora? Esse jogo nem usa mouse. | Hast du gerade die Maus bewegt? Dieses Spiel nutzt keine Maus. |
| **11** | Space 키가 고장 난 게 아니라, 본인이 너무 빨리 뗀 겁니다. | 空格键没坏，是你松得太早了。 | Your Spacebar isn't broken — you just let go too early. | Пробел не сломан — ты просто рано его отпустил. | Sua barra de espaço não quebrou — você que soltou cedo demais. | Deine Leertaste ist nicht kaputt — du hast nur zu früh losgelassen. |
| **12** | 정확히 28.4° 기울여서 0.60초 충전한 뒤 놓으시면 됩니다. 간단하죠? | 只需精准倾斜28.4°蓄力0.60秒松手就行，很简单吧？ | Just lean exactly 28.4°, charge for 0.60s, and release. Easy! | Просто наклонись ровно на 28.4°, зажми на 0.60с и отпусти. Легко! | Incline exatos 28,4°, carregue por 0,60s e solte. Moleza, né? | Einfach exakt 28,4° neigen, 0,60s laden und loslassen. Simpel! |
| **13** | 두 발로 착지하면 한 발보다 훨씬 안정적입니다. (직접 해 보시길 바랍니다.) | 双脚落地比单脚稳得多。（建议您亲自试试。） | Landing on two feet is much stabler than one. (Try it sometime.) | На двух ногах стоять стабильнее, чем на одной. (Попробуй как-нибудь.) | Pousar com os dois pés é bem mais estável. (Tente um dia.) | Auf zwei Füßen landet es sich stabiler als auf einem. (Probier's mal.) |
| **14** | 10초는 생각보다 깁니다. 물론 당신이 방금 날려 먹은 10초는 빼고요. | 10秒其实挺长的——当然不包括你刚白白浪费的那10秒。 | 10 seconds is longer than it looks. Except the 10 you just wasted. | 10 секунд — это немало. Кроме тех, что ты только что потратил впустую. | 10 segundos é bastante tempo. Exceto os 10 que você acabou de jogar fora. | 10 Sekunden sind länger als gedacht. Außer die, die du gerade vergeudet hast. |
| **15** | 폭탄 목걸이의 빨간 불이 빠르게 깜빡인다는 건, 이미 늦었다는 뜻입니다. | 炸弹项圈红灯狂闪时，说明你已经来不及了。 | When the bomb collar blinks fast, it's already too late. | Если ошейник мигает быстро — ты уже опоздал. | Se a coleira-bomba pisca rápido, já era. | Wenn das Bombenhalsband schnell blinkt, ist es bereits zu spät. |
| **16** | 머리와 양팔이 날아가도 당황하지 마세요. 어차피 배달에 꼭 필요한 부위는 아니었습니다. | 头和胳膊飞了别慌，反正配送也不太需要它们。 | Don't panic if your head and arms fly off. They were optional anyway. | Не паникуй, если отлетели голова и руки — для доставки они лишние. | Sem pânico se a cabeça e os braços voarem — eram opcionais mesmo. | Keine Panik, wenn Kopf und Arme abfliegen — die waren eh optional. |
| **17** | 폭발로 머리만 현관에 들어가도 0점입니다. 고객은 자판기를 시켰지 머리를 시킨 게 아닙니다. | 炸飞后只有头进门是0分。顾客点的是贩卖机，不是人头。 | Landing just your head on the porch scores 0. The customer ordered a vending machine, not a head. | Одна голова на пороге — 0 очков. Клиент заказывал автомат, а не голову. | Só a cabeça na porta vale 0. O cliente pediu uma máquina, não uma cabeça. | Nur der Kopf an der Tür bringt 0 Punkte. Der Kunde bestellte einen Automaten, keinen Kopf. |
| **18** | 700점도 점수입니다. 물론 1,000점보다는 300점 적지만요. | 700分也是分，虽然比1,000分整整少了300分。 | 700 points still counts! Sure, it's 300 less than 1,000, though. | 700 очков — тоже результат. Хоть и на 300 меньше тысячи. | 700 pontos também é ponto. Só 300 a menos que 1.000, claro. | 700 Punkte sind auch Punkte. Wenn auch 300 weniger als 1.000. |
| **19** | 좁은 구멍에 근육 팔이 걸렸나요? 10초만 가만히 계시면 팔이 알아서 떨어집니다. | 肌肉胳膊卡在窄洞里了？原地等10秒，胳膊会自动脱落。 | Buff arms stuck in a narrow slot? Wait 10 seconds and they'll detach themselves. | Накачанные руки застряли в узком окне? Подожди 10 секунд — сами отвалятся. | Braços musculosos presos na fenda? Espere 10s que eles se soltam sozinhos. | Muskelarme im Schlitz verhakt? Warte 10 Sek., dann fallen sie von selbst ab. |
| **20** | 얼음 위에서 미끄러진다면, 미끄러지지 않도록 조심하세요. | 如果你在冰上打滑了，下次小心别打滑就行。 | If you keep slipping on ice, try not slipping. | Скользишь на льду? Постарайся не скользить. | Tá escorregando no gelo? Toma cuidado pra não escorregar. | Rutschst du auf dem Eis aus? Pass auf, dass du nicht ausrutschst. |
| **21** | 아치 천장에 머리를 박았다면, 다음엔 머리를 박지 마세요. | 撞到拱门顶了？那下次别撞头。 | Bonked your head on the arch? Try not bonking it next time. | Ударился головой об арку? В следующий раз не бейся. | Bateu a cabeça no arco? Na próxima, tente não bater. | Kopf am Bogen gestoßen? Stoß ihn dir nächstes Mal einfach nicht. |
| **22** | 45° 반발 벽에 정확히 맞추면 멋있게 들어갑니다. 못 맞추면 멋없게 떨어집니다. | 精准撞上45°反弹墙就能帅气进门，撞歪了就狼狈坠落。 | Hit the 45° rebound wall cleanly for a stylish finish. Miss it for an ugly fall. | Попадёшь в стену под 45° — влетишь красиво. Промахнёшься — упадёшь нелепо. | Acertou a parede de 45°, entra com estilo. Errou, cai sem graça. | Triff die 45°-Prallwand sauber für Stil. Verfehlst du sie, fällst du peinlich. |
| **23** | 징검다리가 좁아 보인다면 착각이 아닙니다. 진짜 좁습니다. | 觉得跳石很窄？不是错觉，它是真的窄。 | If the stepping stones look narrow, it's not your eyes — they really are. | Кажется, что камни узкие? Не кажется — они реально узкие. | As pedras parecem estreitas? Não é impressão, são mesmo. | Wirken die Trittsteine schmal? Keine Täuschung — sie sind winzig. |
| **24** | 기울이다가 키를 떼도 계속 기웁니다. 네, 의도한 겁니다. | 松开倾斜键后还会继续歪？没错，故意的。 | Keep tilting even after letting go? Yep, that's intentional. | Продолжаешь заваливаться, даже отпустив кнопку? Да, так задумано. | Continua inclinando depois de soltar a tecla? Sim, é proposital. | Du kippst nach dem Loslassen weiter? Ja, das ist Absicht. |
| **25** | 넘어지지 않으면 R 키를 누를 필요가 없습니다. | 只要不摔倒，就用不着按 R 键。 | If you don't fall over, you never have to press R. | Если не падать, клавиша R вообще не понадобится. | Se você não cair, nem precisa apertar R. | Wenn du nicht umfällst, brauchst du R gar nicht zu drücken. |
| **26** | R 키를 너무 세게 누르면 키보드가 아파합니다. 어차피 또 누를 거 살살 누르세요. | 别把 R 键拍太狠，键盘会疼的。反正一会儿还得按，轻点儿。 | Don't slam the R key so hard — you'll be pressing it again soon anyway. | Не бей так сильно по R — клавиатуре больно, а жать её ещё не раз. | Não esmague a tecla R — você vai apertar de novo daqui a pouco mesmo. | Hau nicht so auf R — du drückst es eh gleich wieder. |
| **27** | F6을 누르면 시간제한이 꺼집니다. 자존심도 같이 꺼지긴 하지만요. | 按 F6 可关闭倒计时，顺便也会关掉你的自尊心。 | Press F6 to disable the timer. It also disables your pride, though. | Нажми F6, чтобы отключить таймер. Вместе с гордостью, правда. | Aperte F6 para desligar o cronômetro. Seu orgulho desliga junto, mas tudo bem. | Drücke F6, um den Timer abzuschalten. Dein Stolz geht allerdings mit aus. |
| **28** | V 키로 배경을 바꾸면 기분은 좋아집니다. 실력은 그대로지만요. | 按 V 换风景能改善心情，虽然技术还是老样子。 | Press V to change the scenery for a mood boost. Your skill stays the same, though. | Клавиша V меняет фон для настроения. Скилл, увы, остаётся прежним. | Aperte V para mudar o cenário e aliviar a mente. A habilidade continua igual, porém. | Mit V wechselst du die Kulisse für bessere Laune. Dein Skill bleibt aber gleich. |
| **29** | 혹시 방금 '이번 판만 하고 끈다'고 생각하셨나요? 아까도 그렇게 말씀하셨습니다. | 刚才是不是想“再玩最后一把就关”？你刚才也是这么说的。 | Thinking "just one more try"? You said that ten tries ago. | Подумал «последняя попытка и всё»? Ты это уже говорил. | Pensou "só mais essa e eu paro"? Você disse a mesma coisa antes. | Dachtest du gerade „nur noch ein Versuch“? Das sagtest du vorhin schon. |
| **30** | 배달에 실패할 때마다 자판기 안의 탄산음료가 흔들립니다. 고객이 퍽이나 좋아하겠네요. | 每次配送失败，机里的汽水都会被晃匀。顾客肯定“开心”极了。 | Every failed run shakes the sodas inside. The customer will be thrilled. | Каждый провал взбалтывает газировку внутри. Клиент будет «в восторге». | A cada falha o refrigerante chacoalha lá dentro. O cliente vai adorar. | Jeder Fehlversuch schüttelt die Limo drin durch. Der Kunde wird begeistert sein. |

---

## 3. 추후 인게임 현지화 적용 시 기술 주의사항 (참고)

1. **폰트 글리프 확인 필수**: 현재 `FF_BagelFatOne`과 `FF_DunggeunmisoB`는 한글+라틴 기본 글리프 중심이므로, **중국어 간체(`zh-CN`)·러시아어 키릴 문자(`ru-RU`)·독일어/포르투갈어 확장 라틴(`ä, ö, ü, ß, ã, ç, é`)** 적용 시 `CompositeFont` 폴백 폰트(예: `Noto Sans SC / Noto Sans Bold` 또는 게임 스타일에 맞는 라운드 디스플레이 폰트) 등록이 필요합니다.
2. **텍스트 길이 여유**: 독일어(`de-DE`)와 러시아어(`ru-RU`)는 한국어 대비 평균 1.4~1.8배 길므로, `CourierMenuHUD.cpp`의 `FPainter::Text()` 자동 축소 폭(`Width` 파라미터)과 `CourierHUD.cpp` 결과 행의 좌측 여백을 확인해야 합니다.
3. **CSV 병행 제공**: 추후 UE StringTable(`LOCTABLE`) 임포트가 편하도록 동일 내용을 `Localization_Top5.csv`에도 함께 저장했습니다.
