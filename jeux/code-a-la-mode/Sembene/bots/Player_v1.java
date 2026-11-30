import java.util.*;

// V1 - Wood 3: one order at a time. Take a dish from the dishwasher, add what the best-paying customer wants from
// the crates (blueberries, ice cream), then deliver at the window. A dish holding something no customer wants is
// emptied at the dishwasher. Reads everything the input gives (so it keeps working in the next leagues), and a
// guard turns any error into WAIT so the bot never crashes.
class Player {

    static String[] kitchen = new String[7];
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
        if (myItem.equals("NONE")) {
            return use('D', "dish");
        }
        if (!myItem.startsWith("DISH")) {
            return use('D', "?");   // holding food without a dish: not expected in Wood 3
        }
        List<String> onDish = new ArrayList<>(Arrays.asList(myItem.split("-")));
        onDish.remove("DISH");
        for (String item : onDish) {
            if (!wanted.contains(item)) {
                return use('D', "empty the dish");   // something this order doesn't want
            }
        }
        for (String item : wanted) {
            if (!onDish.contains(item)) {
                return use(crateFor(item), item.toLowerCase());
            }
        }
        return use('W', "serve");
    }
}
