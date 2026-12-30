#include "localization.h"
#include "memory_safety.h"
#include "language.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static LocalizationState localization_state = {0};

void localization_init(void* state) {
    LocalizationState* ls = (LocalizationState*)state;
    ls->locale_count = 0;
    ls->active_locale = -1;
    ls->string_count = 0;
    ls->loaded = 0;
    ls->translation_count = 0;
    ls->avg_confidence = 0.0f;
    safe_strcpy(ls->fallback_locale, "en_US", sizeof(ls->fallback_locale));

    localization_add_locale(ls, "en_US", "en", "US", "UTF-8", "English (United States)");
    localization_add_locale(ls, "en_GB", "en", "GB", "UTF-8", "English (United Kingdom)");
    localization_add_locale(ls, "ar_SA", "ar", "SA", "UTF-8", "العربية (المملكة العربية السعودية)");
    localization_add_locale(ls, "ar_EG", "ar", "EG", "UTF-8", "العربية (مصر)");
    localization_add_locale(ls, "zh_CN", "zh", "CN", "UTF-8", "中文 (中国)");
    localization_add_locale(ls, "zh_TW", "zh", "TW", "UTF-8", "中文 (台灣)");
    localization_add_locale(ls, "es_ES", "es", "ES", "UTF-8", "Español (España)");
    localization_add_locale(ls, "es_MX", "es", "MX", "UTF-8", "Español (México)");
    localization_add_locale(ls, "fr_FR", "fr", "FR", "UTF-8", "Français (France)");
    localization_add_locale(ls, "de_DE", "de", "DE", "UTF-8", "Deutsch (Deutschland)");
    localization_add_locale(ls, "ja_JP", "ja", "JP", "UTF-8", "日本語 (日本)");
    localization_add_locale(ls, "ko_KR", "ko", "KR", "UTF-8", "한국어 (대한민국)");
    localization_add_locale(ls, "ru_RU", "ru", "RU", "UTF-8", "Русский (Россия)");
    localization_add_locale(ls, "pt_BR", "pt", "BR", "UTF-8", "Português (Brasil)");
    localization_add_locale(ls, "it_IT", "it", "IT", "UTF-8", "Italiano (Italia)");

    ls->locales[0].timezone[0] = '\0';
    safe_strcpy(ls->locales[0].currency_code, "USD", sizeof(ls->locales[0].currency_code));
    ls->locales[0].currency_rate = 1.0f;
    ls->locales[0].first_day_of_week = 0;
    safe_strcpy(ls->locales[0].date_format, "%m/%d/%Y", sizeof(ls->locales[0].date_format));
    safe_strcpy(ls->locales[0].time_format, "%I:%M %p", sizeof(ls->locales[0].time_format));
    safe_strcpy(ls->locales[0].datetime_format, "%m/%d/%Y %I:%M %p", sizeof(ls->locales[0].datetime_format));
    ls->locales[0].is_rtl = 0;

    ls->locales[2].timezone[0] = '\0';
    safe_strcpy(ls->locales[2].currency_code, "SAR", sizeof(ls->locales[2].currency_code));
    ls->locales[2].currency_rate = 3.75f;
    ls->locales[2].first_day_of_week = 0;
    safe_strcpy(ls->locales[2].date_format, "%d/%m/%Y", sizeof(ls->locales[2].date_format));
    safe_strcpy(ls->locales[2].time_format, "%H:%M", sizeof(ls->locales[2].time_format));
    safe_strcpy(ls->locales[2].datetime_format, "%d/%m/%Y %H:%M", sizeof(ls->locales[2].datetime_format));
    ls->locales[2].is_rtl = 1;

    ls->locales[4].timezone[0] = '\0';
    safe_strcpy(ls->locales[4].currency_code, "CNY", sizeof(ls->locales[4].currency_code));
    ls->locales[4].currency_rate = 7.2f;
    ls->locales[4].first_day_of_week = 1;
    safe_strcpy(ls->locales[4].date_format, "%Y年%m月%d日", sizeof(ls->locales[4].date_format));
    safe_strcpy(ls->locales[4].time_format, "%H:%M", sizeof(ls->locales[4].time_format));
    safe_strcpy(ls->locales[4].datetime_format, "%Y年%m月%d日 %H:%M", sizeof(ls->locales[4].datetime_format));
    ls->locales[4].is_rtl = 0;

    localization_set_locale(ls, "en_US");
    localization_load_strings(ls, "en_US");

    printf("[Localization] Module initialized with %d locales\n", ls->locale_count);
}

void localization_run(void* state) {
    (void)state;
}

void localization_cleanup(void* state) {
    LocalizationState* ls = (LocalizationState*)state;
    if (ls) {
        printf("[Localization] Active locale: %s\n", ls->active_locale >= 0 ?
               ls->locales[ls->active_locale].code : "none");
        printf("[Localization] Loaded strings: %d\n", ls->string_count);
        printf("[Localization] Translation count: %ld\n", ls->translation_count);
    }
}

int localization_add_locale(LocalizationState* ls, const char* code, const char* language,
                           const char* country, const char* encoding, const char* name) {
    if (!ls || !code || ls->locale_count >= MAX_LOCALES) return -1;

    Locale* loc = &ls->locales[ls->locale_count];
    strncpy(loc->code, code, MAX_LOCALE_CODE - 1);
    loc->code[MAX_LOCALE_CODE - 1] = '\0';
    strncpy(loc->language, language, 7);
    loc->language[7] = '\0';
    strncpy(loc->country, country, 7);
    loc->country[7] = '\0';
    strncpy(loc->encoding, encoding, 15);
    loc->encoding[15] = '\0';
    strncpy(loc->name, name, 63);
    loc->name[63] = '\0';
    loc->timezone[0] = '\0';
    loc->currency_code[0] = '\0';
    loc->currency_rate = 1.0f;
    loc->first_day_of_week = 0;
    loc->date_format[0] = '\0';
    loc->time_format[0] = '\0';
    loc->datetime_format[0] = '\0';
    loc->is_rtl = 0;

    ls->locale_count++;
    return 0;
}

int localization_set_locale(LocalizationState* ls, const char* code) {
    if (!ls || !code) return -1;

    for (int i = 0; i < ls->locale_count; i++) {
        if (strcmp(ls->locales[i].code, code) == 0) {
            ls->active_locale = i;
            ls->loaded = 1;
            return 0;
        }
    }
    return -1;
}

Locale* localization_get_locale(LocalizationState* ls, const char* code) {
    if (!ls || !code) return NULL;

    for (int i = 0; i < ls->locale_count; i++) {
        if (strcmp(ls->locales[i].code, code) == 0) {
            return &ls->locales[i];
        }
    }
    return NULL;
}

Locale* localization_get_active_locale(LocalizationState* ls) {
    if (!ls || ls->active_locale < 0 || ls->active_locale >= ls->locale_count) return NULL;
    return &ls->locales[ls->active_locale];
}

int localization_add_string(LocalizationState* ls, const char* key, const char* value) {
    if (!ls || !key || !value || ls->string_count >= MAX_STRINGS) return -1;

    for (int i = 0; i < ls->string_count; i++) {
        if (strcmp(ls->strings[i].key, key) == 0) {
            strncpy(ls->strings[i].value, value, MAX_STRING_VALUE - 1);
            ls->strings[i].value[MAX_STRING_VALUE - 1] = '\0';
            return 0;
        }
    }

    strncpy(ls->strings[ls->string_count].key, key, MAX_STRING_KEY - 1);
    ls->strings[ls->string_count].key[MAX_STRING_KEY - 1] = '\0';
    strncpy(ls->strings[ls->string_count].value, value, MAX_STRING_VALUE - 1);
    ls->strings[ls->string_count].value[MAX_STRING_VALUE - 1] = '\0';
    ls->string_count++;
    return 0;
}

const char* localization_get_string(LocalizationState* ls, const char* key) {
    if (!ls || !key) return key;

    for (int i = 0; i < ls->string_count; i++) {
        if (strcmp(ls->strings[i].key, key) == 0) {
            return ls->strings[i].value;
        }
    }
    return key;
}

int localization_load_strings(LocalizationState* ls, const char* locale_code) {
    if (!ls) return -1;

    ls->string_count = 0;

    if (strncmp(locale_code, "en", 2) == 0) {
        localization_add_string(ls, "welcome", "Welcome");
        localization_add_string(ls, "hello", "Hello");
        localization_add_string(ls, "goodbye", "Goodbye");
        localization_add_string(ls, "yes", "Yes");
        localization_add_string(ls, "no", "No");
        localization_add_string(ls, "cancel", "Cancel");
        localization_add_string(ls, "save", "Save");
        localization_add_string(ls, "delete", "Delete");
        localization_add_string(ls, "edit", "Edit");
        localization_add_string(ls, "help", "Help");
        localization_add_string(ls, "error", "Error");
        localization_add_string(ls, "success", "Success");
        localization_add_string(ls, "loading", "Loading...");
        localization_add_string(ls, "search", "Search");
        localization_add_string(ls, "settings", "Settings");
        localization_add_string(ls, "file", "File");
        localization_add_string(ls, "edit_menu", "Edit");
        localization_add_string(ls, "view", "View");
        localization_add_string(ls, "exit", "Exit");
        localization_add_string(ls, "about", "About");
        localization_add_string(ls, "language", "Language");
        localization_add_string(ls, "translation", "Translation");
        localization_add_string(ls, "knowledge", "Knowledge");
        localization_add_string(ls, "intelligence", "Intelligence");
        localization_add_string(ls, "learning", "Learning");
        localization_add_string(ls, "thinking", "Thinking");
    } else if (strncmp(locale_code, "ar", 2) == 0) {
        localization_add_string(ls, "welcome", "مرحبا بك");
        localization_add_string(ls, "hello", "مرحبا");
        localization_add_string(ls, "goodbye", "وداعا");
        localization_add_string(ls, "yes", "نعم");
        localization_add_string(ls, "no", "لا");
        localization_add_string(ls, "cancel", "إلغاء");
        localization_add_string(ls, "save", "حفظ");
        localization_add_string(ls, "delete", "حذف");
        localization_add_string(ls, "edit", "تعديل");
        localization_add_string(ls, "help", "مساعدة");
        localization_add_string(ls, "error", "خطأ");
        localization_add_string(ls, "success", "نجاح");
        localization_add_string(ls, "loading", "جاري التحميل...");
        localization_add_string(ls, "search", "بحث");
        localization_add_string(ls, "settings", "الإعدادات");
        localization_add_string(ls, "file", "ملف");
        localization_add_string(ls, "edit_menu", "تعديل");
        localization_add_string(ls, "view", "عرض");
        localization_add_string(ls, "exit", "خروج");
        localization_add_string(ls, "about", "حول");
        localization_add_string(ls, "language", "لغة");
        localization_add_string(ls, "translation", "ترجمة");
        localization_add_string(ls, "knowledge", "معرفة");
        localization_add_string(ls, "intelligence", "ذكاء");
        localization_add_string(ls, "learning", "تعلم");
        localization_add_string(ls, "thinking", "تفكير");
    } else if (strncmp(locale_code, "zh", 2) == 0) {
        localization_add_string(ls, "welcome", "欢迎");
        localization_add_string(ls, "hello", "你好");
        localization_add_string(ls, "goodbye", "再见");
        localization_add_string(ls, "yes", "是");
        localization_add_string(ls, "no", "否");
        localization_add_string(ls, "cancel", "取消");
        localization_add_string(ls, "save", "保存");
        localization_add_string(ls, "delete", "删除");
        localization_add_string(ls, "edit", "编辑");
        localization_add_string(ls, "help", "帮助");
        localization_add_string(ls, "error", "错误");
        localization_add_string(ls, "success", "成功");
        localization_add_string(ls, "loading", "加载中...");
        localization_add_string(ls, "search", "搜索");
        localization_add_string(ls, "settings", "设置");
        localization_add_string(ls, "file", "文件");
        localization_add_string(ls, "edit_menu", "编辑");
        localization_add_string(ls, "view", "查看");
        localization_add_string(ls, "exit", "退出");
        localization_add_string(ls, "about", "关于");
        localization_add_string(ls, "language", "语言");
        localization_add_string(ls, "translation", "翻译");
        localization_add_string(ls, "knowledge", "知识");
        localization_add_string(ls, "intelligence", "智能");
        localization_add_string(ls, "learning", "学习");
        localization_add_string(ls, "thinking", "思考");
    } else if (strncmp(locale_code, "es", 2) == 0) {
        localization_add_string(ls, "welcome", "Bienvenido");
        localization_add_string(ls, "hello", "Hola");
        localization_add_string(ls, "goodbye", "Adiós");
        localization_add_string(ls, "yes", "Sí");
        localization_add_string(ls, "no", "No");
        localization_add_string(ls, "cancel", "Cancelar");
        localization_add_string(ls, "save", "Guardar");
        localization_add_string(ls, "delete", "Eliminar");
        localization_add_string(ls, "edit", "Editar");
        localization_add_string(ls, "help", "Ayuda");
        localization_add_string(ls, "error", "Error");
        localization_add_string(ls, "success", "Éxito");
        localization_add_string(ls, "loading", "Cargando...");
        localization_add_string(ls, "search", "Buscar");
        localization_add_string(ls, "settings", "Configuración");
        localization_add_string(ls, "file", "Archivo");
        localization_add_string(ls, "edit_menu", "Editar");
        localization_add_string(ls, "view", "Ver");
        localization_add_string(ls, "exit", "Salir");
        localization_add_string(ls, "about", "Acerca de");
        localization_add_string(ls, "language", "Idioma");
        localization_add_string(ls, "translation", "Traducción");
        localization_add_string(ls, "knowledge", "Conocimiento");
        localization_add_string(ls, "intelligence", "Inteligencia");
        localization_add_string(ls, "learning", "Aprendizaje");
        localization_add_string(ls, "thinking", "Pensando");
    } else if (strncmp(locale_code, "fr", 2) == 0) {
        localization_add_string(ls, "welcome", "Bienvenue");
        localization_add_string(ls, "hello", "Bonjour");
        localization_add_string(ls, "goodbye", "Au revoir");
        localization_add_string(ls, "yes", "Oui");
        localization_add_string(ls, "no", "Non");
        localization_add_string(ls, "cancel", "Annuler");
        localization_add_string(ls, "save", "Enregistrer");
        localization_add_string(ls, "delete", "Supprimer");
        localization_add_string(ls, "edit", "Modifier");
        localization_add_string(ls, "help", "Aide");
        localization_add_string(ls, "error", "Erreur");
        localization_add_string(ls, "success", "Succès");
        localization_add_string(ls, "loading", "Chargement...");
        localization_add_string(ls, "search", "Rechercher");
        localization_add_string(ls, "settings", "Paramètres");
        localization_add_string(ls, "file", "Fichier");
        localization_add_string(ls, "edit_menu", "Modifier");
        localization_add_string(ls, "view", "Affichage");
        localization_add_string(ls, "exit", "Quitter");
        localization_add_string(ls, "about", "À propos");
        localization_add_string(ls, "language", "Langue");
        localization_add_string(ls, "translation", "Traduction");
        localization_add_string(ls, "knowledge", "Connaissance");
        localization_add_string(ls, "intelligence", "Intelligence");
        localization_add_string(ls, "learning", "Apprentissage");
        localization_add_string(ls, "thinking", "Réflexion");
    } else if (strncmp(locale_code, "de", 2) == 0) {
        localization_add_string(ls, "welcome", "Willkommen");
        localization_add_string(ls, "hello", "Hallo");
        localization_add_string(ls, "goodbye", "Auf Wiedersehen");
        localization_add_string(ls, "yes", "Ja");
        localization_add_string(ls, "no", "Nein");
        localization_add_string(ls, "cancel", "Abbrechen");
        localization_add_string(ls, "save", "Speichern");
        localization_add_string(ls, "delete", "Löschen");
        localization_add_string(ls, "edit", "Bearbeiten");
        localization_add_string(ls, "help", "Hilfe");
        localization_add_string(ls, "error", "Fehler");
        localization_add_string(ls, "success", "Erfolg");
        localization_add_string(ls, "loading", "Lädt...");
        localization_add_string(ls, "search", "Suchen");
        localization_add_string(ls, "settings", "Einstellungen");
        localization_add_string(ls, "file", "Datei");
        localization_add_string(ls, "edit_menu", "Bearbeiten");
        localization_add_string(ls, "view", "Ansicht");
        localization_add_string(ls, "exit", "Beenden");
        localization_add_string(ls, "about", "Über");
        localization_add_string(ls, "language", "Sprache");
        localization_add_string(ls, "translation", "Übersetzung");
        localization_add_string(ls, "knowledge", "Wissen");
        localization_add_string(ls, "intelligence", "Intelligenz");
        localization_add_string(ls, "learning", "Lernen");
        localization_add_string(ls, "thinking", "Denken");
    } else if (strncmp(locale_code, "ja", 2) == 0) {
        localization_add_string(ls, "welcome", "ようこそ");
        localization_add_string(ls, "hello", "こんにちは");
        localization_add_string(ls, "goodbye", "さようなら");
        localization_add_string(ls, "yes", "はい");
        localization_add_string(ls, "no", "いいえ");
        localization_add_string(ls, "cancel", "キャンセル");
        localization_add_string(ls, "save", "保存");
        localization_add_string(ls, "delete", "削除");
        localization_add_string(ls, "edit", "編集");
        localization_add_string(ls, "help", "ヘルプ");
        localization_add_string(ls, "error", "エラー");
        localization_add_string(ls, "success", "成功");
        localization_add_string(ls, "loading", "読み込み中...");
        localization_add_string(ls, "search", "検索");
        localization_add_string(ls, "settings", "設定");
        localization_add_string(ls, "file", "ファイル");
        localization_add_string(ls, "edit_menu", "編集");
        localization_add_string(ls, "view", "表示");
        localization_add_string(ls, "exit", "終了");
        localization_add_string(ls, "about", "について");
        localization_add_string(ls, "language", "言語");
        localization_add_string(ls, "translation", "翻訳");
        localization_add_string(ls, "knowledge", "知識");
        localization_add_string(ls, "intelligence", "知能");
        localization_add_string(ls, "learning", "学習");
        localization_add_string(ls, "thinking", "思考");
    } else if (strncmp(locale_code, "ko", 2) == 0) {
        localization_add_string(ls, "welcome", "환영합니다");
        localization_add_string(ls, "hello", "안녕하세요");
        localization_add_string(ls, "goodbye", "안녕히 가세요");
        localization_add_string(ls, "yes", "예");
        localization_add_string(ls, "no", "아니요");
        localization_add_string(ls, "cancel", "취소");
        localization_add_string(ls, "save", "저장");
        localization_add_string(ls, "delete", "삭제");
        localization_add_string(ls, "edit", "편집");
        localization_add_string(ls, "help", "도움말");
        localization_add_string(ls, "error", "오류");
        localization_add_string(ls, "success", "성공");
        localization_add_string(ls, "loading", "로드 중...");
        localization_add_string(ls, "search", "검색");
        localization_add_string(ls, "settings", "설정");
        localization_add_string(ls, "file", "파일");
        localization_add_string(ls, "edit_menu", "편집");
        localization_add_string(ls, "view", "보기");
        localization_add_string(ls, "exit", "종료");
        localization_add_string(ls, "about", "정보");
        localization_add_string(ls, "language", "언어");
        localization_add_string(ls, "translation", "번역");
        localization_add_string(ls, "knowledge", "지식");
        localization_add_string(ls, "intelligence", "지능");
        localization_add_string(ls, "learning", "학습");
        localization_add_string(ls, "thinking", "생각");
    } else {
        localization_load_strings(ls, "en_US");
    }

    ls->loaded = 1;
    return 0;
}

/* Locale date/time formats are runtime strings, so strftime
 * cannot be format-checked at compile time (-Wformat=2).
 * Validate every conversion against the C11 strftime set
 * first and fail closed (empty output) on anything else;
 * the scoped diagnostic suppression below covers only the
 * validated call. */
static int localization_strftime_format_valid(const char* fmt) {
    static const char conversions[] = "aAbBcCdDeFgGhHIjklmMnprRStTuUVwWxXyYzZ%";
    for (const char* p = fmt; *p; p++) {
        if (*p != '%') continue;
        p++;
        while (*p == '-' || *p == '_' || *p == '0' || *p == '^' || *p == '#') p++;
        while (*p >= '0' && *p <= '9') p++;
        if (*p == 'E' || *p == 'O') p++;
        if (!*p || !strchr(conversions, *p)) return 0;
    }
    return 1;
}

static void localization_strftime(char* buffer, int buffer_size,
                                  const char* fmt, struct tm* timeinfo) {
    if (!localization_strftime_format_valid(fmt)) {
        buffer[0] = '\0';
        return;
    }
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif
    strftime(buffer, (size_t)buffer_size, fmt, timeinfo);
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
}

char* localization_format_date(LocalizationState* ls, time_t timestamp, char* buffer, int buffer_size) {
    if (!ls || !buffer || buffer_size <= 0) return NULL;

    Locale* loc = localization_get_active_locale(ls);
    if (!loc || !loc->date_format[0]) {
        strncpy(buffer, "Invalid locale", (size_t)(buffer_size - 1));
        buffer[buffer_size - 1] = '\0';
        return buffer;
    }

    struct tm* timeinfo = localtime(&timestamp);
    if (!timeinfo) {
        buffer[0] = '\0';
        return buffer;
    }

    localization_strftime(buffer, buffer_size, loc->date_format, timeinfo);
    return buffer;
}

char* localization_format_time(LocalizationState* ls, time_t timestamp, char* buffer, int buffer_size) {
    if (!ls || !buffer || buffer_size <= 0) return NULL;

    Locale* loc = localization_get_active_locale(ls);
    if (!loc || !loc->time_format[0]) {
        strncpy(buffer, "Invalid locale", (size_t)(buffer_size - 1));
        buffer[buffer_size - 1] = '\0';
        return buffer;
    }

    struct tm* timeinfo = localtime(&timestamp);
    if (!timeinfo) {
        buffer[0] = '\0';
        return buffer;
    }

    localization_strftime(buffer, buffer_size, loc->time_format, timeinfo);
    return buffer;
}

char* localization_format_number(LocalizationState* ls, double number, char* buffer, int buffer_size) {
    (void)ls;
    if (!buffer || buffer_size <= 0) return NULL;
    snprintf(buffer, (size_t)buffer_size, "%.2f", number);
    return buffer;
}

char* localization_format_currency(LocalizationState* ls, double amount, char* buffer, int buffer_size) {
    if (!ls || !buffer || buffer_size <= 0) return NULL;

    Locale* loc = localization_get_active_locale(ls);
    if (!loc) {
        snprintf(buffer, (size_t)buffer_size, "%.2f", amount);
        return buffer;
    }

    double converted = amount * loc->currency_rate;
    const char* symbol = localization_get_currency_symbol(loc->currency_code);

    if (loc->is_rtl) {
        snprintf(buffer, (size_t)buffer_size, "%.2f %s", converted, symbol);
    } else {
        snprintf(buffer, (size_t)buffer_size, "%s%.2f", symbol, converted);
    }
    return buffer;
}

int localization_is_rtl(LocalizationState* ls) {
    if (!ls) return 0;
    Locale* loc = localization_get_active_locale(ls);
    return loc ? loc->is_rtl : 0;
}

const char* localization_get_currency_symbol(const char* currency_code) {
    if (!currency_code) return "";
    if (strcmp(currency_code, "USD") == 0) return "$";
    if (strcmp(currency_code, "SAR") == 0) return "﷼";
    if (strcmp(currency_code, "CNY") == 0) return "¥";
    if (strcmp(currency_code, "EUR") == 0) return "€";
    if (strcmp(currency_code, "GBP") == 0) return "£";
    if (strcmp(currency_code, "JPY") == 0) return "¥";
    if (strcmp(currency_code, "KRW") == 0) return "₩";
    if (strcmp(currency_code, "RUB") == 0) return "₽";
    if (strcmp(currency_code, "BRL") == 0) return "R$";
    if (strcmp(currency_code, "MXN") == 0) return "Mex$";
    return "";
}

LocalizationState* localization_module_state(void) {
    return &localization_state;
}

Module* localization_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "localization", &localization_state,
                      localization_init, localization_run, localization_cleanup);
    }
    return &m;
}

/* Shared text-payload contract (episodic_memory pattern): nonempty,
 * NUL-terminated, no interior NUL, bounded by the destination. */
static int localization_text_payload(const Message* msg, size_t max) {
    return msg && msg->size >= 2 && msg->size <= max &&
           msg->data[msg->size - 1] == '\0' &&
           memchr(msg->data, '\0', msg->size) == msg->data + msg->size - 1;
}

/* Zero-padded fixed field; empty allowed only when allow_empty. */
static int localization_padded_field(const char* field, size_t size,
                                     int allow_empty) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == size || (len == 0 && !allow_empty)) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int localization_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(LocalizationCmdMsg)) return -1;
    LocalizationCmdMsg p;
    memcpy(&p, msg->data, sizeof(p));
    if (p.magic != LOCALIZATION_CMD_MAGIC) return -1;
    LocalizationState* ls = &localization_state;
    if (ls->locale_count < 0 || ls->locale_count > MAX_LOCALES ||
        ls->string_count < 0 || ls->string_count > MAX_STRINGS) return -1;
    switch (p.op) {
    case LOCALIZATION_CMD_SET_LOCALE:
    case LOCALIZATION_CMD_LOAD_STRINGS:
    case LOCALIZATION_CMD_QUERY_ACTIVE: {
        if (!localization_padded_field(p.code, sizeof(p.code), 0) ||
            !localization_padded_field(p.key, sizeof(p.key), 1) ||
            p.key[0] != '\0' ||
            !localization_padded_field(p.value, sizeof(p.value), 1) ||
            p.value[0] != '\0' ||
            !localization_get_locale(ls, p.code)) return -1;
        if (p.op == LOCALIZATION_CMD_SET_LOCALE)
            return localization_set_locale(ls, p.code);
        if (p.op == LOCALIZATION_CMD_LOAD_STRINGS)
            return localization_load_strings(ls, p.code);
        Locale* active = localization_get_active_locale(ls);
        return (active && strcmp(active->code, p.code) == 0) ? 0 : -1;
    }
    case LOCALIZATION_CMD_ADD_STRING:
    case LOCALIZATION_CMD_QUERY_STRING: {
        if (!localization_padded_field(p.code, sizeof(p.code), 1) ||
            p.code[0] != '\0' ||
            !localization_padded_field(p.key, sizeof(p.key), 0)) return -1;
        if (p.op == LOCALIZATION_CMD_QUERY_STRING) {
            if (!localization_padded_field(p.value, sizeof(p.value), 1) ||
                p.value[0] != '\0') return -1;
            for (int i = 0; i < ls->string_count; i++) {
                if (strcmp(ls->strings[i].key, p.key) == 0) return 0;
            }
            return -1; /* key-fallback is not presence */
        }
        if (!localization_padded_field(p.value, sizeof(p.value), 0))
            return -1;
        return localization_add_string(ls, p.key, p.value);
    }
    default:
        return -1;
    }
}

int localization_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST)
        return localization_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        !localization_text_payload(msg, MAX_LOCALE_CODE)) {
        return -1;
    }
    if (!localization_get_locale(&localization_state, msg->data)) {
        return -1;
    }
    return localization_set_locale(&localization_state, msg->data);
}
