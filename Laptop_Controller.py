import streamlit as st
import requests, time, heapq

# --- 1. AI AGENT CONFIGURATION ---
ROBOT_IP = "http://172.25.102.101" # Your ESP32 IP
RFID_MAP = {"1916B0C3":"A","1932A6C3":"B","19F810B7":"C","293187C3":"D","2998A8B7":"E","29E65BB7":"F","49092BB7":"G","39409FB7":"H","398808B7":"I","39E51BB7":"J","39FB97B7":"K","39FD6BB7":"L","4902B3B7":"M"}

# World Map Representation (0:North, 1:East, 2:South, 3:West)
MAP_DATA = {
    "A": {"B": 0, "H": 1}, "B": {"A": 2, "H": 2}, "C": {"J": 2}, "D": {"K": 2, "E": 1},
    "E": {"D": 3, "F": 2}, "F": {"E": 0, "L": 3}, "G": {"I": 0, "M": 1},
    "H": {"A": 3, "B": 0, "I": 1}, "I": {"H": 3, "J": 1, "G": 2},
    "J": {"I": 3, "K": 1, "C": 0, "M": 2}, "K": {"J": 3, "L": 2, "D": 0},
    "L": {"K": 0, "M": 3, "F": 1}, "M": {"G": 3, "L": 1, "J": 0}
}
# X, Y coordinates for Manhattan Heuristic
COORDS = {"A":(0,35),"B":(25,70),"C":(85,70),"D":(120,65),"E":(155,80),"F":(155,30),"G":(55,0),"H":(25,35),"I":(55,35),"J":(85,35),"K":(120,35),"L":(120,0),"M":(85,0)}

# --- 2. AI CORE: A* SEARCH ALGORITHM ---
def a_star(start, end, blocked_edge=None):
    pq = [(0, start)]
    came_from = {start: None}
    cost = {start: 0}
    
    while pq:
        _, curr = heapq.heappop(pq)
        if curr == end: break
        
        for nxt in MAP_DATA[curr]:
            # Rerouting Logic: Skip the edge if it is flagged as blocked
            if blocked_edge and (curr == blocked_edge[0] and nxt == blocked_edge[1]):
                continue 
                
            new_cost = cost[curr] + 1
            if nxt not in cost or new_cost < cost[nxt]:
                cost[nxt] = new_cost
                # Heuristic: Manhattan Distance
                h = abs(COORDS[nxt][0]-COORDS[end][0]) + abs(COORDS[nxt][1]-COORDS[end][1])
                heapq.heappush(pq, (new_cost + h, nxt))
                came_from[nxt] = curr
    
    path = []
    c = end
    while c: path.append(c); c = came_from[c]
    return path[::-1]

# --- 3. USER INTERFACE (Mission Control) ---
st.set_page_config(page_title="Mission Control", layout="wide")
st.title("🚜 LogiBot: AI Strategic Dashboard")

if 'heading' not in st.session_state: st.session_state.heading = 0 # Starts facing North
if 'active' not in st.session_state: st.session_state.active = False
if 'blocked_edges' not in st.session_state: st.session_state.blocked_edges = []

with st.sidebar:
    st.header("Strategic Settings")
    dest = st.selectbox("Target Node", list(MAP_DATA.keys()))
    if st.button("🚀 LAUNCH A* MISSION", use_container_width=True):
        st.session_state.active = True
        st.session_state.goal = dest

# Telemetry Displays
c1, c2, c3 = st.columns(3)
loc_box = c1.empty()
sonar_box = c2.empty()
path_box = c3.empty()

# --- 4. EXECUTION LOOP ---
try:
    # Fetch real-time data from the Agent (ESP32)
    res = requests.get(f"{ROBOT_IP}/DATA", timeout=0.8).json()
    curr_node = RFID_MAP.get(res['rfid'], "Unknown")
    
    loc_box.metric("Current Node", curr_node)
    sonar_box.metric("Obstacle Distance", f"{res['sonar']} cm")

    if st.session_state.active:
        # Check for obstacles (Dynamic Rerouting Trigger)
        if res['sonar'] < 15:
            st.warning("PATH BLOCKED! Recalculating...")
            # Flag the current path as blocked and trigger U-Turn
            # (Logic for finding current intended edge goes here)
            requests.get(f"{ROBOT_IP}/180")
            time.sleep(2)
        
        # If Agent has reached a node and stopped, determine next move
        elif not res['moving']:
            if curr_node == st.session_state.goal:
                st.success("MISSION SUCCESS!")
                st.session_state.active = False
            elif curr_node != "Unknown":
                # AI Decision Phase
                path = a_star(curr_node, st.session_state.goal)
                path_box.write(f"Current Path: {' -> '.join(path)}")
                
                nxt = path[1] # The next node in path
                target_dir = MAP_DATA[curr_node][nxt]
                
                # Turn Logic relative to current Heading
                turn = (target_dir - st.session_state.heading + 4) % 4
                
                if turn == 0: requests.get(f"{ROBOT_IP}/GO")
                elif turn == 1: requests.get(f"{ROBOT_IP}/RIGHT")
                elif turn == 3: requests.get(f"{ROBOT_IP}/LEFT")
                elif turn == 2: requests.get(f"{ROBOT_IP}/180")
                
                st.session_state.heading = target_dir # Update Virtual Compass
                time.sleep(1)

except Exception as e:
    st.error("Waiting for Robot Connection...")

time.sleep(0.5)
st.rerun()