#include <SDL2/SDL.h>
#include <stdio.h>
#include <limits.h>
#include "renderer.h"
#include "microui.h"


static float bg[3] = { 90, 95, 100 };


static void simple_form_window(mu_Context *ctx) {
  /* do window */
  if (mu_begin_window(ctx, "Simple Form", mu_rect(40, 40, 450, 150))) {

    /* three-column layout */
    mu_layout_row(ctx, 3, (int[]) { 80, 170, -1 }, 0);

    /* first column (labels) */
    mu_layout_begin_column(ctx);
    mu_layout_row(ctx, 1, (int[]) { -1 }, 0);
    mu_label(ctx, "Field 1:");
    mu_label(ctx, "Field 2:");
    mu_label(ctx, "Field 3:");
    mu_label(ctx, "Field 4:");
    mu_layout_end_column(ctx);

    /* second column (text inputs) */
    mu_layout_begin_column(ctx);
    mu_layout_row(ctx, 1, (int[]) { -1 }, 0);
    static char text_buffers1[4][128];
    mu_textbox(ctx, text_buffers1[0], sizeof(text_buffers1[0]));
    mu_textbox(ctx, text_buffers1[1], sizeof(text_buffers1[1]));
    mu_textbox(ctx, text_buffers1[2], sizeof(text_buffers1[2]));
    mu_textbox(ctx, text_buffers1[3], sizeof(text_buffers1[3]));
    mu_layout_end_column(ctx);

    /* third column (text inputs) */
    mu_layout_begin_column(ctx);
    mu_layout_row(ctx, 1, (int[]) { -1 }, 0);
    static char text_buffers2[4][128];
    mu_textbox(ctx, text_buffers2[0], sizeof(text_buffers2[0]));
    mu_textbox(ctx, text_buffers2[1], sizeof(text_buffers2[1]));
    mu_textbox(ctx, text_buffers2[2], sizeof(text_buffers2[2]));
    mu_textbox(ctx, text_buffers2[3], sizeof(text_buffers2[3]));
    mu_layout_end_column(ctx);


    mu_end_window(ctx);
  }
}


static void process_frame(mu_Context *ctx) {
  mu_begin(ctx);
  simple_form_window(ctx);
  mu_end(ctx);
}

static int rect_distance(mu_Rect r1, mu_Rect r2) {
    int dx = (r1.x + r1.w/2) - (r2.x + r2.w/2);
    int dy = (r1.y + r1.h/2) - (r2.y + r2.h/2);
    return (dx * dx) + (dy * dy);
}

static void navigate_focus(mu_Context *ctx, int key) {
    if (ctx->last_control_list_idx == 0) {
        return;
    }

    int current_idx = -1;
    for (int i = 0; i < ctx->last_control_list_idx; i++) {
        if (ctx->last_control_list[i].id == ctx->focus) {
            current_idx = i;
            break;
        }
    }

    if (current_idx == -1) { // If no control is focused, focus the first interactive one
        for (int i = 0; i < ctx->last_control_list_idx; i++) {
            if (ctx->last_control_list[i].is_interactive) {
                mu_set_focus(ctx, ctx->last_control_list[i].id);
                return;
            }
        }
        return;
    }

    mu_Rect current_rect = ctx->last_control_list[current_idx].rect;
    int best_candidate = -1;
    int min_dist = INT_MAX;

    for (int i = 0; i < ctx->last_control_list_idx; i++) {
        if (i == current_idx || !ctx->last_control_list[i].is_interactive) {
            continue;
        }

        mu_Rect candidate_rect = ctx->last_control_list[i].rect;
        int is_candidate = 0;

        if (key == MU_KEY_DOWN && candidate_rect.y > current_rect.y && abs(candidate_rect.x - current_rect.x) < current_rect.w) is_candidate = 1;
        else if (key == MU_KEY_UP && candidate_rect.y < current_rect.y && abs(candidate_rect.x - current_rect.x) < current_rect.w) is_candidate = 1;
        else if (key == MU_KEY_RIGHT && candidate_rect.x > current_rect.x && abs(candidate_rect.y - current_rect.y) < current_rect.h) is_candidate = 1;
        else if (key == MU_KEY_LEFT && candidate_rect.x < current_rect.x && abs(candidate_rect.y - current_rect.y) < current_rect.h) is_candidate = 1;

        if (is_candidate) {
            int dist = rect_distance(current_rect, candidate_rect);
            if (dist < min_dist) {
                min_dist = dist;
                best_candidate = i;
            }
        }
    }

    if (best_candidate != -1) {
        mu_set_focus(ctx, ctx->last_control_list[best_candidate].id);
    } else {
        /* re-assert focus on the current control to prevent it from being lost */
        mu_set_focus(ctx, ctx->last_control_list[current_idx].id);
    }
}


static const char button_map[256] = {
  [ SDL_BUTTON_LEFT   & 0xff ] =  MU_MOUSE_LEFT,
  [ SDL_BUTTON_RIGHT  & 0xff ] =  MU_MOUSE_RIGHT,
  [ SDL_BUTTON_MIDDLE & 0xff ] =  MU_MOUSE_MIDDLE,
};

static int key_map[256] = {
  [ SDLK_LSHIFT       & 0xff ] = MU_KEY_SHIFT,
  [ SDLK_RSHIFT       & 0xff ] = MU_KEY_SHIFT,
  [ SDLK_LCTRL        & 0xff ] = MU_KEY_CTRL,
  [ SDLK_RCTRL        & 0xff ] = MU_KEY_ACTION, /* Use RCTRL for action */
  [ SDLK_LALT         & 0xff ] = MU_KEY_ALT,
  [ SDLK_RALT         & 0xff ] = MU_KEY_ALT,
  [ SDLK_RETURN       & 0xff ] = MU_KEY_RETURN,
  [ SDLK_BACKSPACE    & 0xff ] = MU_KEY_BACKSPACE,
};


static int text_width(mu_Font font, const char *text, int len) {
  if (len == -1) { len = strlen(text); }
  return r_get_text_width(text, len);
}

static int text_height(mu_Font font) {
  return r_get_text_height();
}


int main(int argc, char **argv) {
  /* init SDL and renderer */
  SDL_Init(SDL_INIT_EVERYTHING);
  r_init();

  /* init microui */
  mu_Context *ctx = malloc(sizeof(mu_Context));
  mu_init(ctx);
  ctx->text_width = text_width;
  ctx->text_height = text_height;

  static int initial_focus_set = 0;

  /* main loop */
  for (;;) {
    /* handle SDL events */
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      switch (e.type) {
        case SDL_QUIT: exit(EXIT_SUCCESS); break;
        case SDL_MOUSEMOTION: mu_input_mousemove(ctx, e.motion.x, e.motion.y); break;
        case SDL_MOUSEWHEEL: mu_input_scroll(ctx, 0, e.wheel.y * -30); break;
        case SDL_TEXTINPUT: mu_input_text(ctx, e.text.text); break;

        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP: {
          int b = button_map[e.button.button & 0xff];
          if (b && e.type == SDL_MOUSEBUTTONDOWN) { mu_input_mousedown(ctx, e.button.x, e.button.y, b); }
          if (b && e.type ==   SDL_MOUSEBUTTONUP) { mu_input_mouseup(ctx, e.button.x, e.button.y, b);   }
          break;
        }

        case SDL_KEYDOWN:
        case SDL_KEYUP: {
          /* explicitly handle arrow keys for navigation */
          int key_down = (e.type == SDL_KEYDOWN);
          if (e.key.keysym.sym == SDLK_UP) { if(key_down) mu_input_keydown(ctx, MU_KEY_UP); else mu_input_keyup(ctx, MU_KEY_UP); }
          else if (e.key.keysym.sym == SDLK_DOWN) { if(key_down) mu_input_keydown(ctx, MU_KEY_DOWN); else mu_input_keyup(ctx, MU_KEY_DOWN); }
          else if (e.key.keysym.sym == SDLK_LEFT) { if(key_down) mu_input_keydown(ctx, MU_KEY_LEFT); else mu_input_keyup(ctx, MU_KEY_LEFT); }
          else if (e.key.keysym.sym == SDLK_RIGHT) { if(key_down) mu_input_keydown(ctx, MU_KEY_RIGHT); else mu_input_keyup(ctx, MU_KEY_RIGHT); }
          else {
            /* handle other keys via the keymap */
            int c = key_map[e.key.keysym.sym & 0xff];
            if (c && key_down) { mu_input_keydown(ctx, c); }
            if (c && !key_down) { mu_input_keyup(ctx, c);   }
          }
          break;
        }
      }
    }

    /* handle focus navigation immediately after input, using last frame's layout */
    if (ctx->key_pressed & MU_KEY_UP) { navigate_focus(ctx, MU_KEY_UP); }
    if (ctx->key_pressed & MU_KEY_DOWN) { navigate_focus(ctx, MU_KEY_DOWN); }
    if (ctx->key_pressed & MU_KEY_LEFT) { navigate_focus(ctx, MU_KEY_LEFT); }
    if (ctx->key_pressed & MU_KEY_RIGHT) { navigate_focus(ctx, MU_KEY_RIGHT); }

    /* process frame */
    process_frame(ctx);

    /* set initial focus after the first frame has been processed */
    if (!initial_focus_set && ctx->last_control_list_idx > 0) {
        navigate_focus(ctx, 0); /* Call with neutral key to set initial focus */
        initial_focus_set = 1;
    }

    /* render */
    r_clear(mu_color(bg[0], bg[1], bg[2], 255));
    mu_Command *cmd = NULL;
    while (mu_next_command(ctx, &cmd)) {
      switch (cmd->type) {
        case MU_COMMAND_TEXT: r_draw_text(cmd->text.str, cmd->text.pos, cmd->text.color); break;
        case MU_COMMAND_RECT: r_draw_rect(cmd->rect.rect, cmd->rect.color); break;
        case MU_COMMAND_ICON: r_draw_icon(cmd->icon.id, cmd->icon.rect, cmd->icon.color); break;
        case MU_COMMAND_CLIP: r_set_clip_rect(cmd->clip.rect); break;
      }
    }
    r_present();
  }

  return 0;
}

