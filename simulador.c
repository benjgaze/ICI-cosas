#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>
#include "raylib.h" /* REQUIERE INSTALACION
                     *  WINDOWS: Ejecutar siguiente comando en MSYS2/MinGW64: pacman -S mingw-w64-x86_64-raylib
                     *  LINUX: Ejecutar: sudo apt install libraylib-dev
                     *
                     * INSTRUCCIONES DE COMPILACION:
                     *  WINDOWS: gcc simulador.c -o Simulador.exe -lraylib -lgdi32 -lwinmm
                     *  LINUX:   gcc simulador.c -o Simulador -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
                     */
#define SCREEN_W 1200
#define SCREEN_H 600
#define SIM_W 800
#define SIM_H 600
#define SCALE 10
#define X_START 60
#define Y_START 540
#define MAX_POINTS 2000

typedef struct {
    float g;
    float vel;
    float angle;
    float height;
}UserInput_t;

typedef struct {
    float rangeX;
    float max_height;
    float time_sim;
}Output_t;

Output_t startSimulation(float g, float vel, float angle, float height);
Output_t rawCalc(UserInput_t input); // realiza los calculos teoricos
void gradGraph(int baseY, float scaleT, float scaleVal, int stepVal, const char* unit, bool centered); //Funcion para graduar graficos
void printResults(UserInput_t input, Output_t output_data_sim, Output_t output_data_raw);

int main () {

    UserInput_t input;

    printf("/------------------------------/\n");
    printf("  Simulador de movimiento 2D\n");
    printf("\n");
    printf("NOTA: Puede existir margen de error\nde hasta 1.5%% en los resultados de\nla simulacion\n");
    printf("/------------------------------/\n");
    printf("\n");

    printf("Ingrese valor de gravedad (m/s^2):\n");
    scanf("%f", &input.g);

    printf("Ingrese velocidad inicial (m/s):\n");
    scanf("%f", &input.vel);
    
    printf("Ingrese angulo (grados):\n");
    scanf("%f", &input.angle);

    printf("Ingrese altura (m):\n");
    scanf("%f", &input.height);

    Output_t output_data_raw = rawCalc(input);
    Output_t output_data_sim = startSimulation(input.g, input.vel, input.angle, input.height * SCALE);

    printResults(input, output_data_sim, output_data_raw);

    return 0;
}

Output_t rawCalc(UserInput_t input) {

    Output_t result = {0};
    float angle_rad = input.angle * (PI / 180.0f);

    float vx = input.vel * cos(angle_rad);
    float vy = input.vel * sin(angle_rad);
    float g = input.g;
    float h = input.height;

    result.time_sim = (vy + sqrt(pow(vy, 2) + 2 * g * h)) / g; // tiempo de vuelo (MRUA)
    result.rangeX = vx * result.time_sim; // MRU
    result.max_height = h + (pow(vy, 2) / (2 * g));

    return result;
}

Output_t startSimulation(float gr, float vel, float angle, float height) {
    InitWindow(SCREEN_W, SCREEN_H, "Simulador de movimiento 2D");

    float g = gr;
    float initial_vel = vel;
    float angle_deg = angle;
    float angle_rad = angle_deg * (PI / 180.0f);

    //Componentes de velocidad
    float vx = initial_vel * cos(angle_rad);
    float vy = initial_vel * sin(angle_rad);

    float sim_time = 0.0f;
    Vector2 pos_obj = {X_START, Y_START - height};
    Vector2 path[MAX_POINTS];
    int count_points = 0;
    float max_Y = 0.0f;
    bool launched = false;

    SetTargetFPS(30);

    while(!WindowShouldClose()) {
        if(IsKeyPressed(KEY_SPACE)) {
            launched = true;
            sim_time = 0.0f;
            count_points = 0;
            max_Y = 0.0f;
        }

        if(launched) {
            sim_time += GetFrameTime();

            float x = vx * sim_time; //Formula eje horizontal
            float y = (vy * sim_time) - (0.5f * g * pow(sim_time, 2)); //Formula eje vertical

            pos_obj.x = X_START + (x * SCALE);
            pos_obj.y = Y_START - (y * SCALE) - height;

            if((Y_START - pos_obj.y)/SCALE > max_Y) {
                max_Y = (Y_START - pos_obj.y)/SCALE; //Actualiza la altura maxima alcanzada
            }
            if(count_points < MAX_POINTS) {
                path[count_points] = pos_obj;
                count_points++;
            }

            if(pos_obj.y > Y_START) {
                pos_obj.y = Y_START;
                launched = false;
            }
        } else {
            if(IsKeyPressed(KEY_SPACE)) {
                count_points = 0;
            }
        }
        BeginDrawing();
            ClearBackground(WHITE);

            // --- PANTALLA PRINCIPAL SIMULACION ---
            int i;
            //LINEAS VERTICALES
            for(i = X_START; i <= SIM_W; i += SCALE) DrawLine(i, 0, i, SIM_H, LIGHTGRAY); // Hacia la derecha
            for(i = X_START; i >= 0; i -= SCALE) DrawLine(i, 0, i, SIM_H, LIGHTGRAY); // Hacia la izquierda
            //LINEAS HORIZONTALES
            for(int i = Y_START; i <= SIM_H; i += SCALE) DrawLine(0, i, SIM_W, i, LIGHTGRAY); // Hacia abajo
            for(int i = Y_START; i >= 0; i -= SCALE) DrawLine(0, i, SIM_W, i, LIGHTGRAY); // Hacia arriba

            DrawLine(0, Y_START, SIM_W, Y_START, BLACK); //EJE SIM_W
            DrawLine(X_START, 0, X_START, SIM_H, BLACK); //EJE SIM_H

            DrawText("Plano Cartesiano", 100, 10, 20, GRAY);
            DrawText("X (m)", SIM_W - 60, Y_START + 10, 20, BLACK);
            DrawText("Y (m)", X_START - 30, 10, 20, BLACK);
            
            DrawCircleV(pos_obj, 10, RED);
            for(i = 1; i < count_points; i++) {
                DrawLineV(path[i - 1], path[i], RED);
            }

            DrawText(TextFormat("Tiempo: %.2f s", sim_time), 200, 40, 20, DARKGRAY);
            DrawText(TextFormat("X: %.2f m | Y: %.2f m", (pos_obj.x - X_START)/SCALE, (Y_START - pos_obj.y)/SCALE), 200, 70, 20, BLUE);
            DrawText(TextFormat("Altura Maxima: %.2f m", max_Y), 200, 100, 20, DARKGRAY);
            DrawText("Presiona ESPACIO para lanzar", 200, 130, 15, GRAY);

            // --- PANEL LATERAL GRAFICOS
            DrawRectangle(SIM_W, 0, 400, SCREEN_H, LIGHTGRAY);
            DrawLine(SIM_W, 0, SIM_W, SCREEN_H, BLACK);

            DrawLine(SIM_W, 150, SCREEN_W, 150, BLACK);
            DrawLine(SIM_W, 300, SCREEN_W, 300, BLACK);
            DrawLine(SIM_W, 450, SCREEN_W, 450, BLACK);
            DrawText("Posicion en X vs Tiempo", SIM_W + 265, 10, 10, BLACK);
            DrawText("Posicion en Y vs Tiempo", SIM_W + 265, 150 + 15, 10, BLACK);
            DrawText("Velocidad en X vs Tiempo", SIM_W + 255, 300 + 15, 10, BLACK);
            DrawText("Velocidad en Y vs Tiempo", SIM_W + 255, 450 + 15, 10, BLACK);

            float graph_t = 20.0f; // 1seg  = 20px
            float graph_p = 2.0f;  // 1m  = 2px
            float graph_v = 2.5f;  // 1m/s  = 2.5px
            float heightG = height/SCALE;

            gradGraph(150, graph_t, graph_p, 10, "m", false);
            gradGraph(300, graph_t, graph_p, 10, "m", false);
            gradGraph(450, graph_t, graph_v, 10, "m/s", false);
            gradGraph(600, graph_t, graph_v, 10, "m/s", true);

            int j;
            for(j = 1; j < count_points; j++) {
                float t_prev = (float)(j - 1) * GetFrameTime();
                float t_curr = (float)j * GetFrameTime();
                int base_grafico1 = 150; // El final del primer cuadro


                DrawLine(SIM_W + (t_prev * graph_t), 150 - ((vx * t_prev) * graph_p), SIM_W + (t_curr * graph_t), 150 - ((vx * t_curr) * graph_p), RED); // pos X vs tiempo

                float y_prev = (vy * t_prev) - (0.5f * g * pow(t_prev, 2));
                float y_curr = (vy * t_curr) - (0.5f * g * pow(t_curr, 2));

                DrawLine(SIM_W + (t_prev * graph_t), 300 - (y_prev * graph_p) - heightG * graph_p, SIM_W + (t_curr * graph_t), 300 - (y_curr * graph_p) - heightG * graph_p, BLUE); // pos Y vs tiempo

                DrawLine(SIM_W + (t_prev * graph_t), 450 - (vx * graph_v) - heightG * graph_v, SIM_W + (t_curr * graph_t), 450 - (vx * graph_v) - heightG * graph_v, DARKGREEN); // vel X vs tiempo

                float vy_prev = vy - (g * t_prev);
                float vy_curr = vy - (g * t_curr);

                DrawLine(SIM_W + (t_prev * graph_t), 525 - (vy_prev * graph_v) - heightG * graph_v, SIM_W + (t_curr * graph_t), 525 - (vy_curr * graph_v) - heightG * graph_v, RED); // vel Y vs tiempo
            }
            EndDrawing();
    }

    Output_t output;
    output.rangeX = (pos_obj.x - X_START) / SCALE;
    output.max_height = max_Y;
    output.time_sim = sim_time;

    return output;

    CloseWindow();
}

void gradGraph(int baseY, float scaleT, float scaleVal, int stepVal, const char* unit, bool centered) {
    int t;
    for (t = 0; t <= 20; t++) {
        int x_tick = SIM_W + (t * scaleT);
        if (x_tick <= SCREEN_W) {
            DrawLine(x_tick, baseY - 2, x_tick, baseY + 2, BLACK);
            if (t % 2 == 0) DrawText(TextFormat("%ds", t), x_tick - 5, baseY + 5, 10, DARKGRAY);
        }
    }

    int offset_y;
    if(centered) {
        offset_y = 75;
    } else {
        offset_y = 0;
    }
    int orig_y = baseY - offset_y;
    DrawLine(SIM_W, orig_y, SCREEN_W, orig_y, BLACK);

    int v;
    for (v = -100; v <= 100; v += stepVal) {
        int y_tick = orig_y - (v * scaleVal);
        if (y_tick > baseY - 150 && y_tick <= baseY) {
            DrawLine(SIM_W - 3, y_tick, SIM_W + 3, y_tick, BLACK);
            if (v != 0 || !centered) {
                DrawText(TextFormat("%d%s", v, unit), SIM_W + 5, y_tick - 5, 10, DARKGRAY);
            }
        }
    }
}

void printResults(UserInput_t input, Output_t output_data_sim, Output_t output_data_raw) {
    FILE *file_results;
    file_results = fopen("output_log.txt", "a");

    if(file_results == NULL) {
        printf("Error al crear/abrir el archivo.\n");
        exit(0);
    }

    float percent_diff = ((fabs(output_data_sim.rangeX - output_data_raw.rangeX))/((output_data_sim.rangeX + output_data_raw.rangeX) / 2)) * 100;

    fprintf(file_results, "----------------------------------------------------------------------------------------\n");
    fprintf(file_results, "DATOS || GRAVEDAD: %.2f m/s^2 | VELOCIDAD: %.2f m/s | ANGULO: %.2f grados | ALTURA: %.2f m\n", input.g, input.vel, input.angle, input.height);
    fprintf(file_results, "     RESULTADOS SIMULACION || ALCANCE: %.2f m | ALTURA MAXIMA: %.2f m | TIEMPO: %.2f s\n", output_data_sim.rangeX, output_data_sim.max_height, output_data_sim.time_sim);
    fprintf(file_results, "     RESULTADOS TEORICOS   || ALCANCE: %.2f m | ALTURA MAXIMA: %.2f m | TIEMPO: %.2f s\n", output_data_raw.rangeX, output_data_raw.max_height, output_data_raw.time_sim);
    fprintf(file_results, "DIFERENCIA PORCENTUAL: %.3f%%\n", percent_diff);
    fprintf(file_results, "----------------------------------------------------------------------------------------\n");

    fclose(file_results);
}