import java.util.*;

// V4 - Zones and predicted ghosts: a 10-turn path search against ghosts predicted with probabilities, aiming
// for the best zone, with V3's room check. Exactly as committed in f040cf5. CodinGame: 3356.
// Every version is a complete bot: paste it into CodinGame as it is (the class must be named Player).

class Player {

    static final String MOVERIGHT = "A";
    static final String MOVENONE = "B";
    static final String MOVEUP = "C";
    static final String MOVEDOWN = "D";
    static final String MOVELEFT = "E";

    // the four directions, in the order of the inputs: up, right, down, left
    static final int[] DX = {0, 1, 0, -1};
    static final int[] DY = {-1, 0, 1, 0};
    static final String[] MOVES = {MOVEUP, MOVERIGHT, MOVEDOWN, MOVELEFT};

    static final char UNKNOWN = '\u00B7';
    static final char FREE = '_';
    static final char WALL = '#';
    static final int FAR = 1000000;   // "never reached"
    static final int ENOUGH_ROOM = 60;    // a move leading to fewer safe cells looks like a trap
    static final int STRATEGY = 4;        // 3: room to escape (explore), 4: zones and predicted ghosts (planV4)

    public static void main(String args[]) {
        Scanner in = new Scanner(System.in);
        int mazeHeight = in.nextInt();
        int mazeWidth = in.nextInt();
        int coordsCount = in.nextInt();
        in.nextLine();

        // what each cell is: UNKNOWN, FREE or WALL
        char[][] maze = new char[mazeHeight][mazeWidth];
        for (char[] row : maze) {
            Arrays.fill(row, UNKNOWN);
        }

        // how many turns I have spent on each cell
        int[][] visits = new int[mazeHeight][mazeWidth];

        int ghostCount = coordsCount - 1;   // everyone except me
        int[] ghostX = new int[ghostCount];
        int[] ghostY = new int[ghostCount];
        int[] previousX = new int[ghostCount];   // where each ghost was last turn
        int[] previousY = new int[ghostCount];
        int count = 1;

        // game loop
        while (true) {
            char[] around = new char[4];
            for (int d = 0; d < 4; d++) {
                around[d] = in.nextLine().charAt(0);
            }
            for (int i = 0; i < ghostCount; i++) {
                previousX[i] = ghostX[i];
                previousY[i] = ghostY[i];
                ghostX[i] = in.nextInt();
                ghostY[i] = in.nextInt();
                if (count == 1) {   // no history yet
                    previousX[i] = ghostX[i];
                    previousY[i] = ghostY[i];
                }
                maze[ghostY[i]][ghostX[i]] = FREE;   // a ghost walks here, so it's a path
            }
            int myX = in.nextInt();   // I'm last
            int myY = in.nextInt();
            in.nextLine();

            visits[myY][myX]++;
            maze[myY][myX] = FREE;
            for (int d = 0; d < 4; d++) {
                maze[wrap(myY + DY[d], mazeHeight)][wrap(myX + DX[d], mazeWidth)] = around[d];
            }

            System.err.println("turn " + count + ", me: " + myX + " " + myY);
            printMaze(maze, visits, myX, myY, ghostX, ghostY);

            int[][] ghostDistance = ghostDistances(maze, ghostX, ghostY, previousX, previousY);
            String action = STRATEGY == 4
                    ? planV4(maze, visits, ghostDistance, myX, myY, ghostX, ghostY, previousX, previousY)
                    : explore(maze, visits, ghostDistance, myX, myY);
            System.out.println(action);
            count++;
        }
    }

    // The maze is a torus: leaving on one side brings you back on the other
    static int wrap(int value, int size) {
        return (value + size) % size;
    }

    // Moves the closest ghost needs to reach each cell.
    // Ghosts don't turn back, so their first step can't be the cell they just left.
    static int[][] ghostDistances(char[][] maze, int[] ghostX, int[] ghostY, int[] previousX, int[] previousY) {
        int height = maze.length;
        int width = maze[0].length;
        int[][] closest = new int[height][width];
        for (int[] row : closest) {
            Arrays.fill(row, FAR);
        }
        for (int i = 0; i < ghostX.length; i++) {
            int[][] distance = new int[height][width];
            for (int[] row : distance) {
                Arrays.fill(row, FAR);
            }
            ArrayDeque<int[]> queue = new ArrayDeque<>();
            distance[ghostY[i]][ghostX[i]] = 0;
            queue.add(new int[]{ghostX[i], ghostY[i]});
            while (!queue.isEmpty()) {
                int[] cell = queue.poll();
                int current = distance[cell[1]][cell[0]];
                closest[cell[1]][cell[0]] = Math.min(closest[cell[1]][cell[0]], current);
                for (int d = 0; d < 4; d++) {
                    int x = wrap(cell[0] + DX[d], width);
                    int y = wrap(cell[1] + DY[d], height);
                    if (maze[y][x] == WALL || distance[y][x] != FAR) {
                        continue;
                    }
                    if (current == 0 && x == previousX[i] && y == previousY[i]) {
                        continue;
                    }
                    distance[y][x] = current + 1;
                    queue.add(new int[]{x, y});
                }
            }
        }
        return closest;
    }

    // Strategy 1: among the moves that leave enough room, go towards the nearest unvisited cell.
    // If every move looks like a trap, take the one with the most room.
    static String explore(char[][] maze, int[][] visits, int[][] ghostDistance, int myX, int myY) {
        int height = maze.length;
        int width = maze[0].length;
        String action = MOVENONE;
        int bestRoom = -1;
        int bestDot = FAR;
        int bestVisits = FAR;
        int bestGhost = -1;

        for (int d = 0; d < 4; d++) {
            int x = wrap(myX + DX[d], width);
            int y = wrap(myY + DY[d], height);
            if (maze[y][x] != FREE || ghostDistance[y][x] <= 1) {
                continue;   // a wall, or a cell a ghost could enter this turn
            }
            int[] result = lookAhead(maze, visits, ghostDistance, myX, myY, x, y);
            int room = Math.min(result[0], ENOUGH_ROOM);
            int dot = result[1];
            boolean better = room > bestRoom
                    || (room == bestRoom && dot < bestDot)
                    || (room == bestRoom && dot == bestDot && visits[y][x] < bestVisits);
            if (better) {
                bestRoom = room;
                bestDot = dot;
                bestVisits = visits[y][x];
                action = MOVES[d];
            }
        }
        System.err.println(action.equals(MOVENONE) ? "plan: escape" : "plan: dot, " + action);
        if (!action.equals(MOVENONE)) {
            return action;
        }
        // no safe move: take the least bad one, or stay
        bestGhost = ghostDistance[myY][myX];
        for (int d = 0; d < 4; d++) {
            int x = wrap(myX + DX[d], width);
            int y = wrap(myY + DY[d], height);
            if (maze[y][x] == FREE && ghostDistance[y][x] > bestGhost) {
                bestGhost = ghostDistance[y][x];
                action = MOVES[d];
            }
        }
        return action;
    }

    // BFS after a first move to (startX, startY), through cells I reach before any ghost.
    // Returns {number of safe cells, distance to the nearest unvisited one}.
    static int[] lookAhead(char[][] maze, int[][] visits, int[][] ghostDistance,
                           int myX, int myY, int startX, int startY) {
        int height = maze.length;
        int width = maze[0].length;
        int[][] distance = new int[height][width];
        for (int[] row : distance) {
            Arrays.fill(row, FAR);
        }
        distance[myY][myX] = 0;   // don't count coming straight back as room
        distance[startY][startX] = 1;
        ArrayDeque<int[]> queue = new ArrayDeque<>();
        queue.add(new int[]{startX, startY});
        int room = 0;
        int dot = FAR;
        while (!queue.isEmpty()) {
            int[] cell = queue.poll();
            int current = distance[cell[1]][cell[0]];
            room++;
            if (visits[cell[1]][cell[0]] == 0 && dot == FAR) {
                dot = current;
            }
            for (int d = 0; d < 4; d++) {
                int x = wrap(cell[0] + DX[d], width);
                int y = wrap(cell[1] + DY[d], height);
                if (maze[y][x] == WALL || distance[y][x] != FAR || ghostDistance[y][x] <= current + 1) {
                    continue;
                }
                distance[y][x] = current + 1;
                queue.add(new int[]{x, y});
            }
        }
        return new int[]{room, dot};
    }

    // ------------------------------------------------------------------------------------------
    // Strategy V4: proportional zones, predicted ghosts and a bounded path search
    // ------------------------------------------------------------------------------------------
    static final int HORIZON = 10;           // turns simulated ahead
    static final double CHASE = 0.9;         // chance a ghost takes the move that brings it closest to me
    static final long TIME_LIMIT_NS = 60_000_000L;   // stop searching deeper after 60 ms (the limit is 100 ms)
    static final int BEAM = 200;             // paths kept at each turn of the search
    static final int ZONE_SIZE = 7;          // target side of a zone, in cells
    static final double UNKNOWN_DOT = 0.5;   // an unknown cell may be a dot or a wall
    static final double SURVIVAL_WEIGHT = 40;   // value of being alive at the end of the horizon
    static final double ROOM_WEIGHT = 4;     // value of ending with room to escape
    static final double ZONE_WEIGHT = 3;     // value of ending close to the target zone

    // One candidate path: where it ends, the cells it went through, and what it is worth so far
    static class Path {
        int x, y, firstMove, length;
        int[] cells = new int[HORIZON + 1];   // y * width + x of each cell, to avoid counting a dot twice
        double alive = 1;                     // probability of not having met a ghost
        double points;                        // expected new cells eaten
        double score;
    }

    static String planV4(char[][] maze, int[][] visits, int[][] ghostDistance, int myX, int myY,
                         int[] ghostX, int[] ghostY, int[] previousX, int[] previousY) {
        long startTime = System.nanoTime();
        int height = maze.length;
        int width = maze[0].length;
        double[][][] danger = predictGhosts(maze, myX, myY, ghostX, ghostY, previousX, previousY);
        int[][] toZone = distanceToTargetZone(maze, visits, ghostDistance, myX, myY);

        Path start = new Path();
        start.x = myX;
        start.y = myY;
        start.firstMove = -1;
        List<Path> beam = new ArrayList<>();
        beam.add(start);

        for (int t = 1; t <= HORIZON; t++) {
            if (t > 2 && System.nanoTime() - startTime > TIME_LIMIT_NS) {
                break;   // out of time: plan with the turns searched so far
            }
            Map<Integer, Path> bestAt = new HashMap<>();   // one path per end cell: the best one
            for (Path p : beam) {
                for (int d = 0; d <= 4; d++) {             // 4 = stay
                    int x = d == 4 ? p.x : wrap(p.x + DX[d], width);
                    int y = d == 4 ? p.y : wrap(p.y + DY[d], height);
                    if (maze[y][x] == WALL) {
                        continue;
                    }
                    // a ghost on this cell now, or on it last turn (we would cross it), catches me
                    double risk = Math.min(1, danger[t][y][x] + danger[t - 1][y][x]);
                    Path n = new Path();
                    n.x = x;
                    n.y = y;
                    n.firstMove = t == 1 ? d : p.firstMove;
                    n.length = p.length + 1;
                    System.arraycopy(p.cells, 0, n.cells, 0, p.length);
                    n.cells[p.length] = y * width + x;
                    n.alive = p.alive * (1 - risk);
                    n.points = p.points + n.alive * dotValue(maze, visits, x, y, p, width);
                    n.score = n.points + SURVIVAL_WEIGHT * n.alive;
                    Path old = bestAt.get(y * width + x);
                    if (old == null || n.score > old.score) {
                        bestAt.put(y * width + x, n);
                    }
                }
            }
            beam = new ArrayList<>(bestAt.values());
            beam.sort((a, b) -> Double.compare(b.score, a.score));
            if (beam.size() > BEAM) {
                beam = new ArrayList<>(beam.subList(0, BEAM));
            }
        }

        // Worst-case safety from V3: only first moves that keep the most room (up to ENOUGH_ROOM) are allowed.
        // The probabilities above are good at choosing a path, but miss two ghosts closing in from both sides.
        boolean[] allowed = new boolean[5];
        int bestRoom = -1;
        int[] room = new int[4];
        for (int d = 0; d < 4; d++) {
            int x = wrap(myX + DX[d], width);
            int y = wrap(myY + DY[d], height);
            room[d] = -1;
            if (maze[y][x] == FREE && ghostDistance[y][x] > 1) {
                room[d] = Math.min(lookAhead(maze, visits, ghostDistance, myX, myY, x, y)[0], ENOUGH_ROOM);
                bestRoom = Math.max(bestRoom, room[d]);
            }
        }
        for (int d = 0; d < 4; d++) {
            allowed[d] = room[d] >= 0 && room[d] >= bestRoom;
        }
        if (bestRoom < 0) {
            return explore(maze, visits, ghostDistance, myX, myY);   // no safe move: V3's escape
        }

        // At the end of the horizon: room to escape and closeness to the target zone also count
        Path best = null;
        for (Path p : beam) {
            if (!allowed[p.firstMove]) {
                continue;
            }
            int endRoom = roomAfter(maze, ghostDistance, p.x, p.y, HORIZON);
            double zone = toZone[p.y][p.x] >= FAR ? 0 : 1.0 / (1 + toZone[p.y][p.x]);
            p.score = p.points + p.alive * (SURVIVAL_WEIGHT
                    + ROOM_WEIGHT * Math.min(endRoom, ENOUGH_ROOM) / ENOUGH_ROOM
                    + ZONE_WEIGHT * zone);
            if (best == null || p.score > best.score) {
                best = p;
            }
        }
        if (best == null) {
            return explore(maze, visits, ghostDistance, myX, myY);   // no planned path starts with an allowed move
        }
        System.err.println("plan V4: " + (best.firstMove == 4 ? "stay" : MOVES[best.firstMove])
                + " alive " + Math.round(best.alive * 100) + "% points " + Math.round(best.points * 10) / 10.0);
        return best.firstMove == 4 ? MOVENONE : MOVES[best.firstMove];
    }

    // What eating this cell is worth: 1 for a known dot, less for an unknown cell, 0 if already eaten
    static double dotValue(char[][] maze, int[][] visits, int x, int y, Path p, int width) {
        if (visits[y][x] > 0) {
            return 0;
        }
        int cell = y * width + x;
        for (int i = 0; i < p.length; i++) {
            if (p.cells[i] == cell) {
                return 0;   // this path already ate it
            }
        }
        return maze[y][x] == UNKNOWN ? UNKNOWN_DOT : 1;
    }

    // For each turn t of the horizon, the chance that a ghost is on each cell.
    // A ghost never turns back and takes the move closest to me with probability CHASE.
    static double[][][] predictGhosts(char[][] maze, int myX, int myY,
                                      int[] ghostX, int[] ghostY, int[] previousX, int[] previousY) {
        int height = maze.length;
        int width = maze[0].length;
        int[][] toMe = bfs(maze, new int[]{myX}, new int[]{myY});
        double[][][] danger = new double[HORIZON + 1][height][width];
        for (int g = 0; g < ghostX.length; g++) {
            // chance[y][x][d]: the ghost is on (x, y), having arrived by direction d (4 = unknown)
            double[][][] chance = new double[height][width][5];
            chance[ghostY[g]][ghostX[g]][directionBetween(previousX[g], previousY[g], ghostX[g], ghostY[g], width, height)] = 1;
            danger[0][ghostY[g]][ghostX[g]] += 1;
            for (int t = 1; t <= HORIZON; t++) {
                double[][][] next = new double[height][width][5];
                for (int y = 0; y < height; y++) {
                    for (int x = 0; x < width; x++) {
                        for (int from = 0; from < 5; from++) {
                            double p = chance[y][x][from];
                            if (p > 0) {
                                spread(maze, toMe, x, y, from, p, next);
                            }
                        }
                    }
                }
                chance = next;
                for (int y = 0; y < height; y++) {
                    for (int x = 0; x < width; x++) {
                        double sum = 0;
                        for (int from = 0; from < 5; from++) {
                            sum += chance[y][x][from];
                        }
                        danger[t][y][x] += sum;
                    }
                }
            }
        }
        return danger;
    }

    // Moves the probability p of a ghost on (x, y), that arrived by direction 'from', one turn ahead
    static void spread(char[][] maze, int[][] toMe, int x, int y, int from, double p, double[][][] next) {
        int height = maze.length;
        int width = maze[0].length;
        int[] options = new int[4];
        int count = 0;
        for (int d = 0; d < 4; d++) {
            boolean back = from < 4 && d == (from + 2) % 4;
            int nx = wrap(x + DX[d], width);
            int ny = wrap(y + DY[d], height);
            if (!back && maze[ny][nx] != WALL) {
                options[count++] = d;
            }
        }
        if (count == 0 && from < 4) {   // a dead end: the only way is back
            int d = (from + 2) % 4;
            if (maze[wrap(y + DY[d], height)][wrap(x + DX[d], width)] != WALL) {
                options[count++] = d;
            }
        }
        if (count == 0) {
            next[y][x][from] += p;   // boxed in: it stays
            return;
        }
        int closest = Integer.MAX_VALUE;
        for (int i = 0; i < count; i++) {
            int d = options[i];
            closest = Math.min(closest, toMe[wrap(y + DY[d], height)][wrap(x + DX[d], width)]);
        }
        int winners = 0;
        for (int i = 0; i < count; i++) {
            int d = options[i];
            if (toMe[wrap(y + DY[d], height)][wrap(x + DX[d], width)] == closest) {
                winners++;
            }
        }
        int others = count - winners;
        for (int i = 0; i < count; i++) {
            int d = options[i];
            int nx = wrap(x + DX[d], width);
            int ny = wrap(y + DY[d], height);
            boolean wins = toMe[ny][nx] == closest;
            double share = others == 0 ? p / winners
                    : wins ? p * CHASE / winners : p * (1 - CHASE) / others;
            next[ny][nx][d] += share;
        }
    }

    // The direction that leads from (fromX, fromY) to (x, y), or 4 when it didn't move
    static int directionBetween(int fromX, int fromY, int x, int y, int width, int height) {
        for (int d = 0; d < 4; d++) {
            if (wrap(fromX + DX[d], width) == x && wrap(fromY + DY[d], height) == y) {
                return d;
            }
        }
        return 4;
    }

    // Moves from the closest of the start cells to each cell, through anything that is not a wall
    static int[][] bfs(char[][] maze, int[] startX, int[] startY) {
        int height = maze.length;
        int width = maze[0].length;
        int[][] distance = new int[height][width];
        for (int[] row : distance) {
            Arrays.fill(row, FAR);
        }
        ArrayDeque<int[]> queue = new ArrayDeque<>();
        for (int i = 0; i < startX.length; i++) {
            distance[startY[i]][startX[i]] = 0;
            queue.add(new int[]{startX[i], startY[i]});
        }
        while (!queue.isEmpty()) {
            int[] cell = queue.poll();
            for (int d = 0; d < 4; d++) {
                int x = wrap(cell[0] + DX[d], width);
                int y = wrap(cell[1] + DY[d], height);
                if (maze[y][x] != WALL && distance[y][x] == FAR) {
                    distance[y][x] = distance[cell[1]][cell[0]] + 1;
                    queue.add(new int[]{x, y});
                }
            }
        }
        return distance;
    }

    // Cells I could still reach from (x, y) before any ghost, if I get there in 'turns' turns
    static int roomAfter(char[][] maze, int[][] ghostDistance, int startX, int startY, int turns) {
        int height = maze.length;
        int width = maze[0].length;
        int[][] distance = new int[height][width];
        for (int[] row : distance) {
            Arrays.fill(row, FAR);
        }
        distance[startY][startX] = turns;
        ArrayDeque<int[]> queue = new ArrayDeque<>();
        queue.add(new int[]{startX, startY});
        int room = 0;
        while (!queue.isEmpty() && room < ENOUGH_ROOM) {
            int[] cell = queue.poll();
            room++;
            int current = distance[cell[1]][cell[0]];
            for (int d = 0; d < 4; d++) {
                int x = wrap(cell[0] + DX[d], width);
                int y = wrap(cell[1] + DY[d], height);
                if (maze[y][x] == WALL || maze[y][x] == UNKNOWN || distance[y][x] != FAR
                        || ghostDistance[y][x] <= current + 1) {
                    continue;   // unknown cells don't count: an escape route must be real
                }
                distance[y][x] = current + 1;
                queue.add(new int[]{x, y});
            }
        }
        return room;
    }

    // Splits the maze into zones of about ZONE_SIZE x ZONE_SIZE cells, scores each zone (dots left,
    // distance from me, ghosts nearby), and returns the distance from each cell to the best zone's dots
    static int[][] distanceToTargetZone(char[][] maze, int[][] visits, int[][] ghostDistance, int myX, int myY) {
        int height = maze.length;
        int width = maze[0].length;
        int zonesX = (width + ZONE_SIZE - 1) / ZONE_SIZE;
        int zonesY = (height + ZONE_SIZE - 1) / ZONE_SIZE;
        double[][] dots = new double[zonesY][zonesX];
        int[][] near = new int[zonesY][zonesX];      // moves from me to the zone's closest cell
        int[][] ghosts = new int[zonesY][zonesX];    // moves from the closest ghost to the zone
        for (int[] row : near) Arrays.fill(row, FAR);
        for (int[] row : ghosts) Arrays.fill(row, FAR);
        int[][] toMe = bfs(maze, new int[]{myX}, new int[]{myY});
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (maze[y][x] == WALL) {
                    continue;
                }
                int zx = x * zonesX / width;
                int zy = y * zonesY / height;
                if (visits[y][x] == 0) {
                    dots[zy][zx] += maze[y][x] == UNKNOWN ? UNKNOWN_DOT : 1;
                }
                near[zy][zx] = Math.min(near[zy][zx], toMe[y][x]);
                ghosts[zy][zx] = Math.min(ghosts[zy][zx], ghostDistance[y][x]);
            }
        }
        int bestX = -1, bestY = -1;
        double bestScore = 0;
        for (int zy = 0; zy < zonesY; zy++) {
            for (int zx = 0; zx < zonesX; zx++) {
                if (dots[zy][zx] < 1 || near[zy][zx] >= FAR) {
                    continue;
                }
                double danger = ghosts[zy][zx] <= near[zy][zx] ? 2 : 1;   // a ghost gets there first
                double score = dots[zy][zx] / (1 + near[zy][zx] / 5.0) / danger;
                if (score > bestScore) {
                    bestScore = score;
                    bestX = zx;
                    bestY = zy;
                }
            }
        }
        // multi-source BFS from the target zone's uneaten cells
        List<int[]> targets = new ArrayList<>();
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (maze[y][x] != WALL && visits[y][x] == 0
                        && (bestX < 0 || (x * zonesX / width == bestX && y * zonesY / height == bestY))) {
                    targets.add(new int[]{x, y});
                }
            }
        }
        int[] tx = new int[targets.size()];
        int[] ty = new int[targets.size()];
        for (int i = 0; i < targets.size(); i++) {
            tx[i] = targets.get(i)[0];
            ty[i] = targets.get(i)[1];
        }
        return bfs(maze, tx, ty);
    }

    // Draws the maze with * for me and G for ghosts, without storing them in it
    static void printMaze(char[][] maze, int[][] visits, int myX, int myY, int[] ghostX, int[] ghostY) {
        for (int y = 0; y < maze.length; y++) {
            StringBuilder row = new StringBuilder();
            for (int x = 0; x < maze[y].length; x++) {
                if (x == myX && y == myY) row.append('*');
                else if (isGhost(x, y, ghostX, ghostY)) row.append('G');
                else if (visits[y][x] > 9) row.append('+');
                else if (visits[y][x] > 0) row.append(visits[y][x]);
                else row.append(maze[y][x]);
            }
            System.err.println(row);
        }
    }

    static boolean isGhost(int x, int y, int[] ghostX, int[] ghostY) {
        for (int i = 0; i < ghostX.length; i++) {
            if (ghostX[i] == x && ghostY[i] == y) {
                return true;
            }
        }
        return false;
    }
}