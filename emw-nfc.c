#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <gui/view.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/menu.h>
#include <input/input.h>
#include <notification/notification.h>
#include <notification/notification_messages.h>
#include <nfc/nfc.h>
#include <storage/storage.h>

#define TAG "EMV_Emulator"
#define MAX_CARDS 10
#define SAVE_PATH "/ext/apps_data/emv_cards.bin"

typedef enum {
    CardTypeVisa,
    CardTypeMastercard,
    CardTypeAmex,
    CardTypeMaestro
} CardType;

typedef struct {
    uint8_t pan[16];
    uint8_t exp_month;
    uint8_t exp_year;
    uint8_t cvv[3];
    CardType type;
    char holder_name[26];
    bool is_contactless;
    uint8_t atc;
    uint8_t un[6];
} EMVCard;

typedef struct {
    Gui* gui;
    NotificationApp* notification;
    FuriMutex* mutex;
    Nfc* nfc;
    EMVCard cards[MAX_CARDS];
    int total_cards;
    int current_card_index;
    bool emulating;
    uint32_t transaction_count;
} EMVEmulatorApp;

static const uint8_t visa_aid[] = {0xA0, 0x00, 0x00, 0x00, 0x03, 0x10, 0x10};
static const uint8_t mc_aid[] = {0xA0, 0x00, 0x00, 0x00, 0x04, 0x10, 0x10};

static void generate_luhn(uint8_t* digits, int length) {
    int sum = 0;
    bool double_digit = false;
    
    for(int i = length - 2; i >= 0; i--) {
        int digit = digits[i];
        if(double_digit) {
            digit *= 2;
            if(digit > 9) digit -= 9;
        }
        sum += digit;
        double_digit = !double_digit;
    }
    
    int check_digit = (10 - (sum % 10)) % 10;
    digits[length - 1] = check_digit;
}

static void generate_card_number(EMVCard* card) {
    uint8_t digits[16];
    
    switch(card->type) {
        case CardTypeVisa:
            digits[0] = 4;
            break;
        case CardTypeMastercard:
            digits[0] = 5;
            digits[1] = 1 + (furi_get_tick() % 5);
            break;
        case CardTypeAmex:
            digits[0] = 3;
            digits[1] = 4 + (furi_get_tick() % 2);
            break;
        default:
            digits[0] = 6;
            break;
    }
    
    for(int i = 2; i < 15; i++) {
        digits[i] = furi_get_tick() % 10;
    }
    
    generate_luhn(digits, 16);
    
    for(int i = 0; i < 8; i++) {
        card->pan[i] = (digits[i * 2] << 4) | digits[i * 2 + 1];
    }
}

static void init_emv_card(EMVCard* card, CardType type) {
    memset(card, 0, sizeof(EMVCard));
    card->type = type;
    card->is_contactless = true;
    card->atc = 0;
    
    generate_card_number(card);
    
    card->exp_year = (2026) % 100;
    card->exp_month = 1 + (furi_get_tick() % 12);
    
    for(int i = 0; i < 3; i++) {
        card->cvv[i] = 1 + (furi_get_tick() % 9);
    }
    
    const char* first_names[] = {"JOHN", "MARY", "DAVID", "SARAH"};
    const char* last_names[] = {"SMITH", "JOHNSON", "WILLIAMS", "BROWN"};
    
    snprintf(card->holder_name, sizeof(card->holder_name), "%s/%s",
             first_names[furi_get_tick() % 4],
             last_names[furi_get_tick() % 4]);
}

static void draw_callback(Canvas* canvas, void* ctx) {
    UNUSED(ctx);
    canvas_clear(canvas);
    
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 10, 15, "EMV NFC Emulator");
    
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 10, 30, "Status: Ready");
    canvas_draw_str(canvas, 10, 45, "Press OK to start");
}

static void input_callback(InputEvent* input_event, void* ctx) {
    UNUSED(input_event);
    UNUSED(ctx);
}

static int32_t emv_emulator_app(void* p) {
    UNUSED(p);
    
    EMVEmulatorApp* app = malloc(sizeof(EMVEmulatorApp));
    app->gui = furi_record_open(RECORD_GUI);
    app->notification = furi_record_open(RECORD_NOTIFICATION);
    app->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    
    app->total_cards = 1;
    app->current_card_index = 0;
    app->emulating = false;
    app->transaction_count = 0;
    
    init_emv_card(&app->cards[0], CardTypeVisa);
    
    View* view = view_alloc();
    view_set_draw_callback(view, draw_callback);
    view_set_input_callback(view, input_callback);
    
    ViewDispatcher* view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_add_view(view_dispatcher, 0, view);
    view_dispatcher_attach_to_gui(view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_switch_to_view(view_dispatcher, 0);
    
    notification_message(app->notification, &sequence_display_backlight_on);
    
    furi_delay_ms(5000);
    
    view_dispatcher_remove_view(view_dispatcher, 0);
    view_dispatcher_free(view_dispatcher);
    view_free(view);
    furi_mutex_release(app->mutex);
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_NOTIFICATION);
    furi_mutex_free(app->mutex);
    free(app);
    
    return 0;
}