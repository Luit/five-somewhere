#include <pebble.h>

#define X_O_CLOCK 5

#define MINUTES_COLOR GColorBabyBlueEyes
#define HOURS_COLOR GColorBabyBlueEyes
#define BG_COLOR GColorBlack
#define TICKS_COLOR GColorWhite

#define INSET 1
#define THICKNESS 20

#define HOUR_ANGLE(hour, minute) ((hour * TRIG_MAX_ANGLE) / 12 + (minute / 12 * TRIG_MAX_ANGLE) / 60)
#define MINUTE_ANGLE(minute) ((minute * TRIG_MAX_ANGLE) / 60)

static Window *s_window;
static Layer *s_canvas;

static char timezones[12][3][12] = {
    {
        // UTC+0
        "Wellington",
        "Ouagadougou",
        "Reykjavik",
    },
    {
        // UTC+1
        "Lisbon",
        "London",
        "Rabat",
    },
    {
        // UTC+2
        "Madrid",
        "Paris",
        "Rome",
    },
    {
        // UTC+3
        "Athens",
        "Nairobi",
        "Ankara",
    },
    {
        // UTC+4
        "Baku",
        "Muscat",
        "Dubai",
    },
    {
        // UTC+5
        "Islamabad",
        "Astana",
        "Tashkent",
    },
    {
        // UTC+6
        "Dhaka",
        "Bishkek",
        "Thimphu",
    },
    {
        // UTC+7
        "Bangkok",
        "Jakarta",
        "Hanoi",
    },
    {
        // UTC+8
        "Singapore",
        "Beijing",
        "Taipei",
    },
    {
        // UTC+9
        "Seoul",
        "Tokyo",
        "Pyongyang",
    },
    {
        // UTC+10
        "Guam",
        "Sydney",
        "Vladivostok",
    },
    {
        // UTC+11 / UTC-1
        "Praia",
        "Nuuk",
        "Noumea",
    },
};

static int s_hours, s_minutes;

static void layer_update_proc(Layer *layer, GContext *ctx)
{
  GRect bounds = layer_get_bounds(layer);

  GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD);
  graphics_context_set_text_color(ctx, GColorWhite);

  GRect text_bounds = GRect(bounds.origin.x, bounds.origin.y + (bounds.size.h / 2) - 10, bounds.size.w, 14);
  graphics_draw_text(ctx, timezones[((X_O_CLOCK + 24) - s_hours) % 12][rand() % 3], font, text_bounds, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);

  int32_t angle = MINUTE_ANGLE(s_minutes);
  GRect frame = grect_inset(bounds, GEdgeInsets(4 * INSET));
  graphics_context_set_fill_color(ctx, MINUTES_COLOR);
  graphics_fill_radial(ctx, frame, GOvalScaleModeFitCircle, THICKNESS, angle - (TRIG_MAX_ANGLE / 60), angle + (TRIG_MAX_ANGLE / 60));

  angle = HOUR_ANGLE(X_O_CLOCK, s_minutes);
  frame = grect_inset(bounds, GEdgeInsets((2 * THICKNESS + 4) * INSET));
  graphics_context_set_fill_color(ctx, HOURS_COLOR);
  graphics_fill_radial(ctx, frame, GOvalScaleModeFitCircle, THICKNESS, angle - (TRIG_MAX_ANGLE / 60), angle + (TRIG_MAX_ANGLE / 60));

  for (int i = 0; i < 60; i++) {
    int32_t angle = MINUTE_ANGLE(i);
    graphics_context_set_fill_color(ctx, TICKS_COLOR);
    graphics_fill_radial(ctx, bounds, GOvalScaleModeFitCircle, i % 5 == 0 ? THICKNESS * 3 + 4 * INSET: THICKNESS + 4 * INSET, angle - 0x50, angle + 0x50);
  }
}

static void window_load(Window *window)
{
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  s_canvas = layer_create(bounds);
  layer_set_update_proc(s_canvas, layer_update_proc);
  layer_add_child(window_layer, s_canvas);
}

static void window_unload(Window *window)
{
  layer_destroy(s_canvas);
  window_destroy(s_window);
}

void main_window_push()
{
  s_window = window_create();
  window_set_background_color(s_window, BG_COLOR);
  window_set_window_handlers(s_window, (WindowHandlers){
                                           .load = window_load,
                                           .unload = window_unload,
                                       });
  window_stack_push(s_window, true);
}

void main_window_update(int hours, int minutes)
{
  s_hours = hours;
  s_minutes = minutes;
  layer_mark_dirty(s_canvas);
}

static void tick_handler(struct tm *time_now, TimeUnits changed)
{
  time_t timestamp = mktime(time_now);
  struct tm *gmtime_now = gmtime(&timestamp);
  main_window_update(gmtime_now->tm_hour, gmtime_now->tm_min);
}

int main()
{
  main_window_push();
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  time_t now = time(NULL);
  tick_handler(localtime(&now), MINUTE_UNIT);

  app_event_loop();

  tick_timer_service_unsubscribe();
}
