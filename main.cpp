/**
 * Double Pendulum — Chaos Butterfly Effect Visualizer
 * 
 * Two nearly identical double pendulums start with Δθ₁ = 0.0001 rad.
 * Watch them diverge exponentially, embodying the butterfly effect.
 * 
 * Compile: g++ -std=c++17 -O2 -o double_pendulum main.cpp
 * Run:     ./double_pendulum
 * Keys:    q=quit  r=reset  space=pause
 */

#include <bits/stdc++.h>
using namespace std;

struct State {
    double theta1, omega1;
    double theta2, omega2;
};

struct Config {
    double L1 = 0.2;
    double L2 = 0.2;
    double M1 = 1.0;
    double M2 = 1.0;
    double G  = 9.81;
    double dt = 0.0005;
    double dTheta = 0.0001;  // butterfly perturbation
};

Config CFG;

// Lagrangian equations for double pendulum
array<double,4> derivatives(const State& s) {
    double t1 = s.theta1, w1 = s.omega1;
    double t2 = s.theta2, w2 = s.omega2;
    double L1 = CFG.L1, L2 = CFG.L2;
    double m1 = CFG.M1, m2 = CFG.M2;
    double g  = CFG.G;

    double delta = t1 - t2;
    double sinD  = sin(delta);
    double cosD  = cos(delta);
    double denom = 2*m1 + m2 - m2 * cos(2*delta);

    double a1 = (-g*(2*m1+m2)*sin(t1) - m2*g*sin(t1-2*t2)
                - 2*sinD*m2*(w2*w2*L2 + w1*w1*L1*cosD))
               / (L1 * denom);

    double a2 = (2*sinD*(w1*w1*L1*(m1+m2) + g*(m1+m2)*cos(t1)
                    + w2*w2*L2*m2*cosD))
               / (L2 * denom);

    return {w1, a1, w2, a2};
}

// 4th-order Runge-Kutta
State rk4(const State& s) {
    array<double,4> k1 = derivatives(s);
    State s2{s.theta1 + k1[0]*CFG.dt/2, s.omega1 + k1[1]*CFG.dt/2,
            s.theta2 + k1[2]*CFG.dt/2, s.omega2 + k1[3]*CFG.dt/2};
    array<double,4> k2 = derivatives(s2);
    State s3{s.theta1 + k2[0]*CFG.dt/2, s.omega1 + k2[1]*CFG.dt/2,
            s.theta2 + k2[2]*CFG.dt/2, s.omega2 + k2[3]*CFG.dt/2};
    array<double,4> k3 = derivatives(s3);
    State s4{s.theta1 + k3[0]*CFG.dt, s.omega1 + k3[1]*CFG.dt,
            s.theta2 + k3[2]*CFG.dt, s.omega2 + k3[3]*CFG.dt};
    array<double,4> k4 = derivatives(s4);

    return {
        s.theta1 + (k1[0] + 2*k2[0] + 2*k3[0] + k4[0]) * CFG.dt / 6.0,
        s.omega1 + (k1[1] + 2*k2[1] + 2*k3[1] + k4[1]) * CFG.dt / 6.0,
        s.theta2 + (k1[2] + 2*k2[2] + 2*k3[2] + k4[2]) * CFG.dt / 6.0,
        s.omega2 + (k1[3] + 2*k2[3] + 2*k3[3] + k4[3]) * CFG.dt / 6.0
    };
}

pair<pair<double,double>, pair<double,double>> positions(const State& s) {
    double x1 = CFG.L1 * sin(s.theta1);
    double y1 = CFG.L1 * cos(s.theta1);
    double x2 = x1 + CFG.L2 * sin(s.theta2);
    double y2 = y1 + CFG.L2 * cos(s.theta2);
    return {{x1, y1}, {x2, y2}};
}

double normAngle(double a) {
    while (a > M_PI) a -= 2*M_PI;
    while (a < -M_PI) a += 2*M_PI;
    return a;
}

// ANSI color codes
#define C_BOLD   "\033[1m"
#define C_RESET  "\033[0m"
#define C_CYAN   "\033[36m"
#define C_RED    "\033[31m"
#define C_YELLOW "\033[33m"
#define C_GREEN  "\033[32m"
#define C_MAGENTA "\033[35m"
#define C_DIM    "\033[2m"

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cout << "\033[2J\033[H";
    cout << "\033[?25l";  // hide cursor

    State s1 = {M_PI * 0.7, 0.0, M_PI * 0.9, 0.0};
    State s2 = {s1.theta1 + CFG.dTheta, s1.omega1, s1.theta2, s1.omega2};

    const int TRAIL_LEN = 800;
    deque<pair<double,double>> trail1, trail2;

    double simTime = 0.0;
    bool paused = false;
    bool running = true;

    const int W = 90;
    const int H = 38;
    const double SCALE = 26.0;
    const double CX = W * 0.42;
    const double CY = H * 0.52;

    auto drawFrame = [&](double t) {
        cout << "\033[H";

        cout << "+";
        cout << string(W - 2, '-');
        cout << "+\n";

        double divergence = fabs(normAngle(s1.theta1 - s2.theta1)) * 180.0 / M_PI;
        printf("| 🦋 DOUBLE PENDULUM -- CHAOS BUTTERFLY EFFECT                      |\n");
        printf("| Time: %7.2fs | Δθ₁: %.4f rad | Divergence: %6.1f°                |\n",
               t, CFG.dTheta, divergence);
        cout << "+";
        cout << string(W - 2, '-');
        cout << "+\n";

        // Build pixel grid (char = 0 means empty)
        vector<vector<char>> grid(H, vector<char>(W, 0));

        auto plot = [&](int x, int y, char c) {
            if (x >= 1 && x < W-1 && y >= 1 && y < H-1)
                grid[y][x] = c;
        };

        // Pivot
        int px = (int)round(CX);
        int py = (int)round(CY);
        plot(px, py, '*');

        // Draw trails (cyan · and red ·)
        int i = 0;
        for (auto& p : trail1) {
            int tx = (int)round(p.first * SCALE + CX);
            int ty = (int)round(p.second * SCALE + CY);
            if (i % 3 == 0) plot(tx, ty, ':');
            i++;
        }
        i = 0;
        for (auto& p : trail2) {
            int tx = (int)round(p.first * SCALE + CX);
            int ty = (int)round(p.second * SCALE + CY);
            if (i % 3 == 0) plot(tx, ty, '.');
            i++;
        }

        // Pendulum positions
        auto [pos1, pos2] = positions(s1);
        auto [pos1b, pos2b] = positions(s2);

        int x1 = (int)round(pos1.first * SCALE + CX);
        int y1 = (int)round(pos1.second * SCALE + CY);
        int x2 = (int)round(pos2.first * SCALE + CX);
        int y2 = (int)round(pos2.second * SCALE + CY);
        int x1b = (int)round(pos1b.first * SCALE + CX);
        int y1b = (int)round(pos1b.second * SCALE + CY);
        int x2b = (int)round(pos2b.first * SCALE + CX);
        int y2b = (int)round(pos2b.second * SCALE + CY);

        // Bresenham line drawing
        auto line = [&](int xa, int ya, int xb, int yb, char c) {
            int dx = abs(xb-xa), dy = abs(yb-ya);
            int sx = xa<xb ? 1 : -1, sy = ya<yb ? 1 : -1;
            int err = dx-dy;
            while (true) {
                plot(xa, ya, c);
                if (xa==xb && ya==yb) break;
                int e2 = 2*err;
                if (e2 > -dy) { err -= dy; xa += sx; }
                if (e2 < dx)  { err += dx; ya += sy; }
            }
        };

        // Bob2 endpoints
        plot(x2, y2, 'O');
        plot(x2b, y2b, 'o');

        // Arms
        line(px, py, x1,  y1,  '-');
        line(x1, y1, x2,  y2,  '-');
        line(px, py, x1b, y1b, '=');
        line(x1b, y1b, x2b, y2b, '=');

        // Print grid
        for (int y = 0; y < H; y++) {
            cout << "|";
            for (int x = 0; x < W; x++) {
                char c = grid[y][x];
                if (c == 'O') cout << C_CYAN << "O" << C_RESET;
                else if (c == 'o') cout << C_RED << "o" << C_RESET;
                else if (c == ':') cout << C_CYAN << ":" << C_RESET;
                else if (c == '.') cout << C_RED << "." << C_RESET;
                else if (c == '*') cout << C_YELLOW << "*" << C_RESET;
                else if (c == '-') cout << C_CYAN << "-" << C_RESET;
                else if (c == '=') cout << C_RED << "=" << C_RESET;
                else cout << ' ';
            }
            cout << "|\n";
        }

        cout << "+";
        cout << string(W - 2, '-');
        cout << "+\n";

        double lyapunov = (t > 0.1) ? log(max(divergence / CFG.dTheta, 1e-10)) / t : 0.0;
        lyapunov = max(-5.0, min(10.0, lyapunov));
        const char* sysStr = lyapunov > 0.3 ? "CHAOS" : (lyapunov > 0.0 ? "TRANSITION" : "ORDER");
        const char* sysColor = lyapunov > 0.3 ? C_MAGENTA : (lyapunov > 0.0 ? C_YELLOW : C_GREEN);

        printf("| Lyapunov~%5.2f | System: %s%s%s | q=quit r=reset space=pause    |\n",
               lyapunov, sysColor, sysStr, C_RESET);

        cout << "+";
        cout << string(W - 2, '-');
        cout << "+\n";

        if (paused) printf("| [PAUSED]                                                                   |\n");
        fflush(stdout);
    };

    struct timespec lastDraw = {0, 0};
    while (running) {
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        long long nsElapsed = (now.tv_sec - lastDraw.tv_sec) * 1000000000LL
                            + (now.tv_nsec - lastDraw.tv_nsec);

        if (!paused && nsElapsed >= 16666666) {
            const int SUBSTEPS = 12;
            for (int i = 0; i < SUBSTEPS; i++) {
                s1 = rk4(s1);
                s2 = rk4(s2);
            }
            simTime += CFG.dt * SUBSTEPS;

            auto [p1, p2] = positions(s1);
            auto [p1b, p2b] = positions(s2);
            trail1.push_back({p2.first, p2.second});
            trail2.push_back({p2b.first, p2b.second});
            if ((int)trail1.size() > TRAIL_LEN) trail1.pop_front();
            if ((int)trail2.size() > TRAIL_LEN) trail2.pop_front();

            lastDraw = now;
        }

        drawFrame(simTime);

        // Non-blocking input
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);
        struct timeval tv = {0, 0};
        if (select(STDIN_FILENO+1, &fds, nullptr, nullptr, &tv) > 0) {
            char c;
            if (read(STDIN_FILENO, &c, 1) == 1) {
                if (c == 'q' || c == 'Q') running = false;
                else if (c == 'r' || c == 'R') {
                    s1 = {M_PI * 0.7, 0.0, M_PI * 0.9, 0.0};
                    s2 = {s1.theta1 + CFG.dTheta, s1.omega1, s1.theta2, s1.omega2};
                    trail1.clear(); trail2.clear();
                    simTime = 0.0;
                } else if (c == ' ') {
                    paused = !paused;
                }
            }
        }

        if (!paused) this_thread::sleep_for(chrono::milliseconds(8));
    }

    cout << "\033[?25h";
    cout << C_RESET << "\n🦋 Chaos is the essence of the universe. Goodbye.\n\n";
    return 0;
}