import java.util.*;

// V4 - Bronze: V3 + blueberry tarts (dough, chopped at the board, + blueberries at the crate = raw tart, baked
// in the oven = tart). Plays exactly like V3 when no order wants a tart. Tried and dropped: putting the dough down
// on a table while the oven is busy (9 identical games in Wood 1: about 490 points a game worse than waiting).
class Player {

    static String[] kitchen = new String[7];
    static List<int[]> tableItemPos = new ArrayList<>();
    static List<String> tableItemNames = new ArrayList<>();
    static int meX, meY;
    static String oven = "NONE", partnerItem = "NONE";
    static Map<Character, int[]> equipment = new HashMap<>();   // 'D', 'W', 'B', 'I', ... -> position

    public static void main(String[] args) {
        Scanner in = new Scanner(System.in);
        int numAllCustomers = in.nextInt();
        for (int i = 0; i < numAllCustomers; i++) {
            in.next();
            in.nextInt();
        }
        for (int y = 0; y < 7; y++) {
            kitchen[y] = in.next();
            for (int x = 0; x < kitchen[y].length(); x++) {
                char c = kitchen[y].charAt(x);
                if (c != '.' && c != '#' && c != '0' && c != '1') {
                    equipment.put(c, new int[]{x, y});
                }
            }
        }
        while (true) {
            int turnsRemaining = in.nextInt();
            int myX = in.nextInt(), myY = in.nextInt();
            String myItem = in.next();
            int partnerX = in.nextInt(), partnerY = in.nextInt();
            String partnerHolds = in.next();
            int numTables = in.nextInt();
            List<String> tableItems = new ArrayList<>();
            List<int[]> tablePos = new ArrayList<>();
            for (int i = 0; i < numTables; i++) {
                tablePos.add(new int[]{in.nextInt(), in.nextInt()});
                tableItems.add(in.next());
            }
            String ovenContents = in.next();
            int ovenTimer = in.nextInt();
            int numCustomers = in.nextInt();
            String[] orders = new String[numCustomers];
            int[] awards = new int[numCustomers];
            for (int i = 0; i < numCustomers; i++) {
                orders[i] = in.next();
                awards[i] = in.nextInt();
            }
            tableItemPos = tablePos;
            tableItemNames = tableItems;
            oven = ovenContents;
            partnerItem = partnerHolds;
            meX = myX;
            meY = myY;
            String action;
            try {
                action = decide(myItem, orders, awards);
            } catch (RuntimeException e) {   // never lose a game to a bug
                System.err.println("ERROR " + e);
                action = "WAIT";
            }
            System.out.println(action);
        }
    }

    static String use(char equipmentChar, String note) {
        int[] p = equipment.get(equipmentChar);
        return p == null ? "WAIT; no " + equipmentChar : "USE " + p[0] + " " + p[1] + "; " + note;
    }

    // the crate for each basic dessert
    static char crateFor(String item) {
        switch (item) {
            case "BLUEBERRIES": return 'B';
            case "ICE_CREAM": return 'I';
            case "STRAWBERRIES": return 'S';
            case "DOUGH": return 'H';
            default: return '?';
        }
    }

    static String decide(String myItem, String[] orders, int[] awards) {
        if (orders.length == 0) {
            return "WAIT; no order";
        }
        int best = 0;
        for (int i = 1; i < orders.length; i++) {
            if (awards[i] > awards[best]) {
                best = i;
            }
        }
        List<String> wanted = new ArrayList<>(Arrays.asList(orders[best].split("-")));
        wanted.remove("DISH");
        boolean wantsS = wanted.contains("CHOPPED_STRAWBERRIES");
        boolean wantsC = wanted.contains("CROISSANT");
        boolean wantsT = wanted.contains("TART");
        boolean ovenFree = oven.equals("NONE");
        // something on its way to becoming a croissant / a tart (in the oven, on a table, in the partner's hands)
        boolean croissantComing = has("CROISSANT") || has("DOUGH");
        boolean tartComing = has("TART") || has("RAW_TART") || has("CHOPPED_DOUGH");
        int[] myDish = findDishFor(wanted);   // a dish left on a table, that this order can still use
        List<String> onTableDish = myDish == null ? new ArrayList<>() : contents(tableItemNames.get(myDish[2]));

        if (myItem.equals("NONE")) {
            // food waiting on a table for the oven, now free
            for (String raw : new String[]{"RAW_TART", "DOUGH", "CHOPPED_DOUGH"}) {
                int[] t = findTable(raw);
                if (ovenFree && t != null && (raw.equals("DOUGH") ? wantsC || wantsT : wantsT)) {
                    return "USE " + t[0] + " " + t[1] + "; take " + raw.toLowerCase();
                }
            }
            if (wantsC && !croissantComing && !onTableDish.contains("CROISSANT")) {
                return use('H', "dough for a croissant");   // the oven first: it bakes while we do the rest
            }
            if (wantsT && !tartComing && !onTableDish.contains("TART")) {
                return use('H', "dough for a tart");
            }
            boolean strawberriesToMake = wantsS && findTable("CHOPPED_STRAWBERRIES") == null;
            if (myDish != null && (!strawberriesToMake || onTableDish.contains("CHOPPED_STRAWBERRIES"))) {
                return "USE " + myDish[0] + " " + myDish[1] + "; take the dish back";
            }
            if (strawberriesToMake) {
                return use('S', "strawberries");
            }
            return use('D', "dish");
        }
        if (myItem.equals("DOUGH")) {
            boolean forTart = wantsT && !tartComing && !(wantsC && !croissantComing);   // the same test as when we took it
            if (forTart) {
                return use('C', "chop the dough");
            }
            return use('O', "bake");   // a busy oven: wait in front of it (putting the dough down cost ~490 points a game)
        }
        if (myItem.equals("CHOPPED_DOUGH")) {
            return use('B', "raw tart");
        }
        if (myItem.equals("RAW_TART")) {
            return use('O', "bake the tart");
        }
        if (myItem.equals("STRAWBERRIES")) {
            return use('C', "chop");
        }
        if (!myItem.startsWith("DISH")) {
            if (myDish != null && wanted.contains(myItem) && !onTableDish.contains(myItem)) {
                return "USE " + myDish[0] + " " + myDish[1] + "; onto the dish";
            }
            return use('D', "onto a dish");   // a finished dessert in hand: the dishwasher gives a dish with it
        }
        List<String> onDish = contents(myItem);
        for (String item : onDish) {
            if (!wanted.contains(item)) {
                return use('D', "empty the dish");   // something this order doesn't want
            }
        }
        if (wantsS && !onDish.contains("CHOPPED_STRAWBERRIES")) {
            int[] t = findTable("CHOPPED_STRAWBERRIES");
            if (t != null) {
                return "USE " + t[0] + " " + t[1] + "; take strawberries";
            }
            return putDishDown();
        }
        boolean waitOven = false;
        for (String baked : new String[]{"CROISSANT", "TART"}) {
            if (!wanted.contains(baked) || onDish.contains(baked)) {
                continue;
            }
            int[] t = findTable(baked);
            if (t != null) {
                return "USE " + t[0] + " " + t[1] + "; take the " + baked.toLowerCase();
            }
            if (oven.equals(baked)) {
                return use('O', baked.toLowerCase());
            }
            if (!(baked.equals("CROISSANT") ? croissantComing : tartComing)) {
                return putDishDown();   // free the hands to make it
            }
            waitOven = true;
        }
        for (String item : wanted) {
            if (!onDish.contains(item) && crateFor(item) != '?') {
                return use(crateFor(item), item.toLowerCase());
            }
        }
        if (waitOven) {
            return use('O', "wait for the oven");   // invalid while baking: the chef waits next to the oven
        }
        return use('W', "serve");
    }

    // is this item in the oven, on a table or in the partner's hands?
    static boolean has(String item) {
        return oven.equals(item) || partnerItem.equals(item) || findTable(item) != null;
    }

    static String putDishDown() {
        int[] free = nearestFreeTable();
        return free == null ? use('D', "empty the dish") : "USE " + free[0] + " " + free[1] + "; put the dish down";
    }

    static List<String> contents(String item) {
        List<String> on = new ArrayList<>(Arrays.asList(item.split("-")));
        on.remove("DISH");
        return on;
    }

    // a dish on a table with only things this order wants: {x, y, index in the table list}
    static int[] findDishFor(List<String> wanted) {
        for (int i = 0; i < tableItemNames.size(); i++) {
            String item = tableItemNames.get(i);
            if (item.startsWith("DISH") && wanted.containsAll(contents(item))) {
                int[] p = tableItemPos.get(i);
                return new int[]{p[0], p[1], i};
            }
        }
        return null;
    }

    // a table holding exactly this item, the closest one
    static int[] findTable(String item) {
        int[] best = null;
        for (int i = 0; i < tableItemNames.size(); i++) {
            int[] p = tableItemPos.get(i);
            if (tableItemNames.get(i).equals(item) && (best == null || dist(p) < dist(best))) {
                best = p;
            }
        }
        return best;
    }

    // the closest empty table (a '#' cell with nothing on it)
    static int[] nearestFreeTable() {
        int[] best = null;
        for (int y = 0; y < 7; y++) {
            for (int x = 0; x < kitchen[y].length(); x++) {
                if (kitchen[y].charAt(x) != '#') {
                    continue;
                }
                boolean taken = false;
                for (int[] p : tableItemPos) {
                    taken |= p[0] == x && p[1] == y;
                }
                int[] p = {x, y};
                if (!taken && (best == null || dist(p) < dist(best))) {
                    best = p;
                }
            }
        }
        return best;
    }

    static int dist(int[] p) {
        return Math.abs(p[0] - meX) + Math.abs(p[1] - meY);
    }
}
