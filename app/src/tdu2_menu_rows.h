// tdu2-nx: TDU2-specific game menu rows (originally proposed by Anthème in v15 + menu_proposal,
// integrated into renut_nx_ultimate_base's 5-tab live-preview menu with English, French, and Russian text).
#pragma once

#include <string>

#include "game_menu_pages.h"

namespace tdu2::menu {

// Localized "No effect while the zoom is on." suffix for the 4 resolution rows (by game_menu_text.h language row).
inline constexpr const char* kZoomedHelp[blur::kMenuLanguages] = {
    "No effect while the zoom is on.",
    "Sans effet quand le zoom est actif.",
    "Ohne Wirkung, solange der Zoom an ist.",
    "Nessun effetto con lo zoom attivo.",
    "Sin efecto con el zoom activo.",
    "Nie działa, gdy zoom jest włączony.",
    "Не действует при включённом зуме.",
    "Sem efeito com o zoom ativo.",
    "ズーム中は無効です。",
    "확대 중에는 적용되지 않습니다.",
    "开启缩放时无效。",
    "開啟縮放時無效。",
};

// Flags: Q = quoted string in TOML; R = requires restart (*); D = Graphics -> Resolution page (else Game tab); H = heavy target rebuild.
#define ROW(key, flags, def, en, fr, ru, help_en, help_fr, help_ru) \
  key "\0" flags "\0" def "\0" en "\0" fr "\0" ru "\0" help_en "\0" help_fr "\0" help_ru "\0"
#define C3(en, fr, ru, raw) en "\0" fr "\0" ru "\0" raw "\0"
#define C1(text, raw) text "\0=\0=\0" raw "\0"
#define END "\0"
#define ON_OFF C3("On", "Oui", "Вкл", "true") C3("Off", "Non", "Выкл", "false") END
#define RATES                                                                                              \
  C3("Every frame", "Chaque image", "Каждый кадр", "1")                                                    \
  C3("1 frame in 2", "1 image sur 2", "1 из 2 кадров", "2")                                                \
  C3("1 frame in 3", "1 image sur 3", "1 из 3 кадров", "3")                                                \
  C3("1 frame in 4", "1 image sur 4", "1 из 4 кадров", "4")
#define PX(n) C1(#n " px", #n ".000000")

inline constexpr char kRows[] =
    ROW("renut_vsync", "D", "a",
        "V-sync", "Synchro verticale", "Вертикальная синхронизация",
        "Off: no wait for the screen, but the picture can tear.",
        "Non : pas d'attente de l'écran, mais l'image peut se déchirer.",
        "Выкл: без ожидания экрана, но возможны разрывы кадра.") ON_OFF
    ROW("tdu2_screen_zoom", "DH", "a",
        "Screen zoom", "Zoom de l'écran", "Зум экрана",
        "Enlarges the whole picture, HUD included, and crops the edges. Drawn natively larger, not upscaled: costs GPU time. Replaces the resolution settings while on.",
        "Agrandit toute l'image, HUD compris, et coupe les bords. Dessiné à cette taille, pas étiré : coûte du temps GPU. Remplace les réglages de résolution.",
        "Увеличивает всю картинку вместе с HUD и обрезает края. Рендерится нативно без апскейла: тратит GPU и заменяет настройки разрешения.")
        C3("Off", "Non", "Выкл", "1.000000")
        C1("101.25 %", "1.012500") C1("102.5 %", "1.025000") C1("103.75 %", "1.037500")
        C1("105 %", "1.050000") C1("106.25 %", "1.062500") C1("107.5 %", "1.075000")
        C1("108.75 %", "1.087500") C1("110 %", "1.100000") C1("111.25 %", "1.112500")
        C1("112.5 %", "1.125000") END
    ROW("tdu2_screen_zoom_x", "D", "y",
        "Zoom: left / right", "Zoom : gauche / droite", "Зум: влево / вправо",
        "Moves the zoomed picture; positive is right. Limited to the cropped edge.",
        "Déplace l'image zoomée ; positif : à droite. Limité au bord coupé.",
        "Сдвигает приближённую картинку по горизонтали; плюс — вправо.")
        PX(-48) PX(-46) PX(-44) PX(-42) PX(-40) PX(-38) PX(-36) PX(-34) PX(-32) PX(-30) PX(-28) PX(-26) PX(-24)
        PX(-22) PX(-20) PX(-18) PX(-16) PX(-14) PX(-12) PX(-10) PX(-8) PX(-6) PX(-4) PX(-2) PX(0) PX(2)
        PX(4) PX(6) PX(8) PX(10) PX(12) PX(14) PX(16) PX(18) PX(20) PX(22) PX(24) PX(26) PX(28)
        PX(30) PX(32) PX(34) PX(36) PX(38) PX(40) PX(42) PX(44) PX(46) PX(48) END
    ROW("tdu2_screen_zoom_y", "D", "o",
        "Zoom: up / down", "Zoom : haut / bas", "Зум: вверх / вниз",
        "Moves the zoomed picture; positive is down. Limited to the cropped edge.",
        "Déplace l'image zoomée ; positif : en bas. Limité au bord coupé.",
        "Сдвигает приближённую картинку по вертикали; плюс — вниз.")
        PX(-28) PX(-26) PX(-24) PX(-22) PX(-20) PX(-18) PX(-16) PX(-14) PX(-12) PX(-10) PX(-8) PX(-6) PX(-4)
        PX(-2) PX(0) PX(2) PX(4) PX(6) PX(8) PX(10) PX(12) PX(14) PX(16) PX(18) PX(20) PX(22)
        PX(24) PX(26) PX(28) END
    ROW("tdu2_zoom_skip_border", "D", "a",
        "Zoom: skip hidden border", "Zoom : ignorer le bord caché", "Зум: не рисовать скрытые края",
        "The scene is not drawn where the zoom crops it: faster. Off if brightness or edges look wrong.",
        "La scène n'est pas dessinée là où le zoom la coupe : plus rapide. Non si la luminosité ou les bords sont faux.",
        "Не рендерит обрезанные зумом края сцены (быстрее). Выключи, если по краям заметны артефакты.") ON_OFF
    ROW("renut_anisotropic_filtering", "Q", "a",
        "Texture filtering", "Filtrage des textures", "Фильтрация текстур",
        "Sharper roads in the distance; higher costs GPU time.",
        "Routes plus nettes au loin ; plus haut coûte du temps GPU.",
        "Чётче асфальт вдали; выше значение — больше нагрузка на GPU.")
        C3("Game", "Jeu", "Игра", "Game") C1("2x", "2x") C1("4x", "4x") C1("8x", "8x") C1("16x", "16x") END
    ROW("renut_post_process_precision", "Q", "a",
        "Glow and blur quality", "Qualité halos et flou", "Качество свечения и размытия",
        "High: smoother glow in dark areas, costs GPU time.",
        "Haute : halos plus lisses dans le noir, coûte du temps GPU.",
        "Высокое: более плавные ореолы в темноте, тратит больше GPU.")
        C3("Game", "Jeu", "Игра", "Game") C3("High", "Haute", "Высокое", "High") END
    ROW("tdu2_render_lod_scale", "", "b",
        "World detail", "Détail du monde", "Детализация мира",
        "How far scenery keeps its detail; lower is faster.",
        "Distance à laquelle le décor garde ses détails ; plus bas est plus rapide.",
        "На какой дистанции окружение сохраняет детализацию; ниже — быстрее.")
        C3("High", "Élevé", "Высокая", "1.000000")
        C3("Normal", "Normal", "Обычная", "1.250000")
        C3("Low", "Bas", "Низкая", "1.500000")
        C3("Lowest", "Minimal", "Мин.", "2.000000") END
    ROW("tdu2_grass_scale", "R", "b",
        "Grass amount", "Quantité d'herbe", "Плотность травы",
        "Less grass is faster.",
        "Moins d'herbe est plus rapide.",
        "Меньше травы — выше производительность.")
        C1("25 %", "0.250000") C1("45 %", "0.450000") C1("70 %", "0.700000")
        C3("100 % (Xbox 360)", "100 % (Xbox 360)", "100 % (Xbox 360)", "1.000000") END
    ROW("tdu2_envmap_every", "", "a",
        "Car reflections", "Reflets des voitures", "Отражения на машинах",
        "Less often is faster, but far tree leaves may flicker at lower rates.",
        "Moins souvent est plus rapide, mais les feuilles des arbres lointains peuvent alors scintiller.",
        "Реже — быстрее, но на низких частотах могут слегка мерцать дальние листья.")
        RATES C3("Never", "Jamais", "Выкл", "0") END
    ROW("tdu2_reflect_2d_every", "", "b",
        "Ground and water reflections", "Reflets du sol et de l'eau", "Отражения земли и воды",
        "How often they are drawn; less often is faster.",
        "Leur fréquence ; moins souvent est plus rapide.",
        "Как часто обновляются отражения; реже — быстрее.")
        RATES C3("Never", "Jamais", "Выкл", "0") END
    ROW("tdu2_ocean_every", "", "b",
        "Water waves", "Vagues", "Волны океана",
        "How often the waves move; less often is faster.",
        "Fréquence du mouvement des vagues ; moins souvent est plus rapide.",
        "Как часто обновляется анимация волн; реже — быстрее.") RATES END
    ROW("tdu2_shadow_res_scale", "R", "b",
        "Shadow resolution", "Résolution des ombres", "Разрешение теней",
        "Higher is sharper and costs GPU time.",
        "Plus haut est plus net et coûte du temps GPU.",
        "Выше — чётче тени, но выше нагрузка на GPU.")
        C1("384", "0.500000") C1("512", "0.670000")
        C3("768 (Xbox 360)", "768 (Xbox 360)", "768 (Xbox 360)", "1.000000") END
    ROW("tdu2_shadow_dist_scale", "R", "b",
        "Shadow distance", "Distance des ombres", "Дальность теней",
        "How far shadows are drawn.",
        "Jusqu'où les ombres sont dessinées.",
        "На какую дистанцию отрисовываются тени.")
        C1("70 %", "0.700000") C1("88 %", "0.880000")
        C3("100 % (Xbox 360)", "100 % (Xbox 360)", "100 % (Xbox 360)", "1.000000") END
    ROW("tdu2_shadow_med_every", "", "a",
        "Medium shadows", "Ombres moyennes", "Средние тени",
        "How often medium-distance shadows update; less often is faster but shadows slide while driving.",
        "Fréquence des ombres à distance moyenne ; moins souvent est plus rapide, mais elles glissent en roulant.",
        "Частота обновления средних теней; ниже 1 — быстрее, но тени начинают заметно сдвигаться.") RATES END
    ROW("tdu2_shadow_far_every", "", "a",
        "Far shadows", "Ombres lointaines", "Дальние тени",
        "How often far shadows update; less often is faster but shadows slide while driving.",
        "Fréquence des ombres au loin ; moins souvent est plus rapide, mais elles glissent en roulant.",
        "Частота обновления дальних теней; ниже 1 — быстрее, но тени начинают сдвигаться.") RATES END;

#undef ROW
#undef C3
#undef C1
#undef END
#undef ON_OFF
#undef RATES
#undef PX

struct Reader {
  const char* at = kRows;
  const char* Next() {
    const char* text = at;
    while (*at) ++at;
    ++at;
    return text;
  }
  const char* Pick(const char* en, int lang) {
    const char* fr = Next();
    const char* ru = Next();
    const char* chosen = (lang == 1) ? fr : (lang == 6) ? ru : en;
    return (chosen[0] == '=' && !chosen[1]) ? en : chosen;
  }
  const char* Text(int lang) {
    const char* en = Next();
    return Pick(en, lang);
  }
};

}  // namespace tdu2::menu
