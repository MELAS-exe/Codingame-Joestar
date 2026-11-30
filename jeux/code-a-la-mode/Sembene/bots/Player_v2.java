import java.util.*;

// V2 - Wood 2: V1 + chopped strawberries. With empty hands and an order that wants them: strawberries from the
// crate (S), chop them at the board (C), then USE the dishwasher while holding them, which gives a dish with the
// strawberries already on it. Chopped strawberries left on a table are picked up with the dish. A dish that still
// lacks strawberries is put down on a free table first. Plays exactly like V1 when no order wants strawberries.
class Player {

    static String[] kitchen = new String[7];
    static List<int[]> tableItemPos = new ArrayList<>();
    static List<String> tableItemNames = new ArrayList<>();
    static int meX, meY;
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
            String partnerItem = in.next();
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
        boolean wantsStrawberries = wanted.contains("CHOPPED_STRAWBERRIES");
        int[] myDish = findDishFor(wanted);   // a dish left on a table, that this order can still use
        if (myItem.equals("NONE")) {
            if (myDish != null && (!wantsStrawberries || myDish[2] == 1 || findTable("CHOPPED_STRAWBERRIES") != null)) {
                return "USE " + myDish[0] + " " + myDish[1] + "; take the dish back";
            }
            if (wantsStrawberries && findTable("CHOPPED_STRAWBERRIES") == null) {
                return use('S', "strawberries");
            }
            return use('D', "dish");
        }
        if (myItem.equals("STRAWBERRIES")) {
            return use('C', "chop");
        }
        if (!myItem.startsWith("DISH")) {
            if (myDish != null && myDish[2] == 0 && wanted.contains(myItem)) {
                return "USE " + myDish[0] + " " + myDish[1] + "; onto the dish";
            }
            return use('D', "onto a dish");   // a finished dessert in hand: the dishwasher gives a dish with it
        }
        List<String> onDish = new ArrayList<>(Arrays.asList(myItem.split("-")));
        onDish.remove("DISH");
        for (String item : onDish) {
            if (!wanted.contains(item)) {
                return use('D', "empty the dish");   // something this order doesn't want
            }
        }
        if (wantsStrawberries && !onDish.contains("CHOPPED_STRAWBERRIES")) {
            int[] t = findTable("CHOPPED_STRAWBERRIES");
            if (t != null) {
                return "USE " + t[0] + " " + t[1] + "; take strawberries";
            }
            int[] free = nearestFreeTable();
            if (free != null) {
                return "USE " + free[0] + " " + free[1] + "; put the dish down";
            }
        }
        for (String item : wanted) {
            if (!onDish.contains(item) && crateFor(item) != '?') {
                return use(crateFor(item), item.toLowerCase());
            }
        }
        return use('W', "serve");
    }

    // a dish on a table with only things this order wants: {x, y, 1 if it already has the strawberries}
    static int[] findDishFor(List<String> wanted) {
        for (int i = 0; i < tableItemNames.size(); i++) {
            String item = tableItemNames.get(i);
            if (!item.startsWith("DISH")) {
                continue;
            }
            List<String> on = new ArrayList<>(Arrays.asList(item.split("-")));
            on.remove("DISH");
            if (wanted.containsAll(on)) {
                int[] p = tableItemPos.get(i);
                return new int[]{p[0], p[1], on.contains("CHOPPED_STRAWBERRIES") ? 1 : 0};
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
