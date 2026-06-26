import sys
import pathlib
import pytest
from playwright.sync_api import sync_playwright
import rclpy
from rclpy.node import Node
from std_msgs.msg import Bool, String
from geometry_msgs.msg import Point
import threading
import time
import multiprocessing
from playwright.sync_api import sync_playwright, expect
import glob
import os
import re
import requests

# --- Fix import path so we can find assignment03.web_interface.web_node ---
ROOT = pathlib.Path(__file__).resolve().parents[5]
sys.path.insert(0, str(ROOT))

from secoro_assignments.assignment03.submission_files.web_interface.web_interface import web_node


# ---- Flask + ROS server fixture ----
@pytest.fixture(scope="session", autouse=True)
def flask_ros_server():
    """Start the full Flask+ROS server in a background process for tests."""
    proc = multiprocessing.Process(
        target=web_node.main
    )
    proc.start()
    time.sleep(5)  # Give Flask+ROS time to start
    yield
    proc.terminate()
    proc.join()


# ---- ROS listener node ----
class TestListener(Node):
    def __init__(self):
        super().__init__('test_listener')
        self.sender_msgs = []
        self.receiver_msgs = []
        self.received_flag = []
        self.delivery_validations = []
        self.create_subscription(Point, 'sender_location', self.sender_cb, 10)
        self.create_subscription(Point, 'receiver_location', self.receiver_cb, 10)
        self.create_subscription(Bool, 'receiver_validation', self.received_flag_cb, 10)
        self.create_subscription(Bool, 'delivery_validation', self.delivery_flag_cb, 10)
    def sender_cb(self, msg):
        self.sender_msgs.append(msg)

    def receiver_cb(self, msg):
        self.receiver_msgs.append(msg)

    def received_flag_cb(self, msg):
        self.received_flag.append(msg)

    def delivery_flag_cb(self, msg):
        self.delivery_validations.append(msg)


@pytest.fixture(scope='session')
def ros_listener():
    rclpy.init()
    node = TestListener()
    ros_thread = threading.Thread(target=lambda: rclpy.spin(node), daemon=True)
    ros_thread.start()
    yield node
    node.destroy_node()
    rclpy.shutdown()


# ---- The actual test ----

def test_sender_location_published(ros_listener):
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto("http://localhost:5000")
        page.select_option("#select-own-location", "2.51")
        page.select_option("#select-recipient-location", "2.56")
        page.click("#requestDelivery")

        # warten bis Nachricht da ist
        for _ in range(50):
            if ros_listener.sender_msgs:
                break
            time.sleep(0.1)
        print("sender", ros_listener.sender_msgs)

        msg = ros_listener.sender_msgs[-1]
        assert abs(msg.x - (-0.4)) < 1e-6
        browser.close()



def test_receiver_validation_published(ros_listener):
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto("http://localhost:5000")

        page.select_option("#select-own-location", "2.51")
        page.select_option("#select-recipient-location", "2.56")
        page.click("#requestDelivery")

        page.wait_for_timeout(1000)
        load_input = page.locator("input[id^='loadPw_']").first
        task_id = load_input.get_attribute("id").replace("loadPw_", "")
        load_button = page.locator(f"button[onclick=\"verifyLoaded('{task_id}')\"]")
        load_input.fill("load251")

        load_button.click()
        page.wait_for_timeout(1000)
        recv_input = page.locator(f"#recvPw_{task_id}")
        recv_button = page.locator("button:has-text('Verify Receive')")

        recv_input.fill("receive256")
        recv_button.click()


        for _ in range(50):
            if ros_listener.received_flag:
                break
            time.sleep(0.1)

        assert ros_listener.received_flag[-1].data is True
        browser.close()

def test_receiver_location_pubslished_after_load(ros_listener):
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto("http://localhost:5000")

        page.select_option("#select-own-location", "2.51")


        page.select_option("#select-own-location", "2.51")
        page.select_option("#select-recipient-location", "2.56")
        page.click("#requestDelivery")

        load_input = page.locator("input[id^='loadPw_']").first
        task_id = load_input.get_attribute("id").replace("loadPw_", "")
        load_button = page.locator(f"button[onclick=\"verifyLoaded('{task_id}')\"]")
        load_input.fill("load251")

        load_button.click()
        page.wait_for_timeout(1000)
        recv_input = page.locator(f"#recvPw_{task_id}")
        recv_button = page.locator("button:has-text('Verify Receive')")

        recv_input.fill("receive256")
        recv_button.click()

        # warten bis Nachricht da ist
        for _ in range(50):
            if ros_listener.receiver_msgs:
                break
            time.sleep(0.1)

        msg = ros_listener.receiver_msgs[-1]
        assert abs(msg.x - (0.4)) < 1e-6
        browser.close()



def test_identical_sender_and_recipient(ros_listener):
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto('http://localhost:5000')

        dialog_message = {}
        def handle_dialog(dialog):
            dialog_message['text'] = dialog.message
            dialog.dismiss()

        page.on("dialog", handle_dialog)

        page.select_option("#select-own-location", "2.51")
        page.select_option("#select-recipient-location", "2.51")
        page.click("#requestDelivery")

        page.wait_for_timeout(500)

        assert "Please select valid different locations" in dialog_message['text']
        browser.close()

def test_no_loaded_password(ros_listener):
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto('http://localhost:5000')

        page.select_option("#select-own-location", "2.51")
        page.select_option("#select-recipient-location", "2.55")

        page.click("#requestDelivery")

        page.wait_for_timeout(1000)

        load_input = page.locator("input[id^='loadPw_']").first
        task_id = load_input.get_attribute("id").replace("loadPw_", "")
        load_button = page.locator(f"button[onclick=\"verifyLoaded('{task_id}')\"]")
        load_button.click()

        page.wait_for_timeout(1000)

        message_text1 = page.text_content("#verificationMessage")

        assert "please enter loading password" in  message_text1.lower()

        recv_button = page.locator("button:has-text('Verify Receive')")

        recv_button.click()

        page.wait_for_timeout(1000)

        message_text2 = page.text_content("#verificationMessage")

        assert "please enter receiving password" in message_text2.lower()
        browser.close()

def test_wrong_load_password(ros_listener):
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto("http://localhost:5000")

        page.select_option("#select-own-location", "2.52")
        page.select_option("#select-recipient-location", "2.53")
        page.click("#requestDelivery")

        load_input = page.locator("input[id^='loadPw_']").first
        task_id = load_input.get_attribute("id").replace("loadPw_", "")
        load_button = page.locator(f"button[onclick=\"verifyLoaded('{task_id}')\"]")

        load_input.fill("load251")
        load_button.click()

        page.wait_for_timeout(1000)

        page.wait_for_selector("#verificationMessage.error", timeout=5000)
        message_text = page.text_content("#verificationMessage")
        assert "invalid" in message_text.lower()

        browser.close()


def test_delivery_received_pop_up(ros_listener):
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto("http://localhost:5000")

        page.select_option("#select-own-location", "2.51")
        page.select_option("#select-recipient-location", "2.56")
        page.click("#requestDelivery")

        # --- Verify loading ---
        load_input = page.locator("input[id^='loadPw_']")
        load_button = page.locator("button:has-text('Verify Load')")
        task_id = load_input.get_attribute("id").replace("loadPw_", "")

        load_input.fill("load251")
        load_button.click()
        recv_input = page.locator(f"#recvPw_{task_id}")

        dialog_message = {}

        def handle_dialog(dialog):
            dialog_message['text'] = dialog.message
            dialog.dismiss()

        page.once("dialog", handle_dialog)

        recv_button = page.locator("button:has-text('Verify Receive')")

        recv_input.fill("receive256")
        recv_button.click()
        # wait a bit for socket.on('delivery_summary') to fire
        page.wait_for_timeout(3000)

        print("Dialog message:", dialog_message)
        assert "delivery completed!" in dialog_message['text'].lower()

        browser.close()


def test_multiple_deliveries(ros_listener):
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto("http://localhost:5000")

        # --- First Delivery ---
        page.select_option("#select-own-location", "2.51")
        page.select_option("#select-recipient-location", "2.56")
        page.click("#requestDelivery")

        page.wait_for_selector("#activeDeliveries div")
        task_id_1 = page.eval_on_selector(
            "#activeDeliveries div",
            "el => el.querySelector('p').textContent.split('Task ID: ')[1].trim()"
        )

        # --- Second Delivery ---
        page.select_option("#select-own-location", "2.52")
        page.select_option("#select-recipient-location", "2.53")
        page.click("#requestDelivery")

        page.wait_for_selector("#activeDeliveries div:nth-child(2)")
        task_id_2 = page.eval_on_selector(
            "#activeDeliveries div:nth-child(2)",
            "el => el.querySelector('p').textContent.split('Task ID: ')[1].trim()"
        )

        # Verify first delivery loaded
        page.fill(f"#loadPw_{task_id_1}", "load251")
        page.click(f"button[onclick=\"verifyLoaded('{task_id_1}')\"]")

        # Wait for the receiving input for task 1 to appear
        page.wait_for_selector(f"#recvPw_{task_id_1}")

        page.fill(f"#recvPw_{task_id_1}", "receive256")
        page.click(f"button[onclick=\"verifyReceived('{task_id_1}')\"]")

        # Verify second delivery loaded
        page.fill(f"#loadPw_{task_id_2}", "load252")
        page.click(f"button[onclick=\"verifyLoaded('{task_id_2}')\"]")

        # Wait for the receiving input for task 2 to appear
        page.wait_for_selector(f"#recvPw_{task_id_2}")

        page.fill(f"#recvPw_{task_id_2}", "receive253")
        page.click(f"button[onclick=\"verifyReceived('{task_id_2}')\"]")

        # Wait for ROS flags
        for _ in range(50):
            if len(ros_listener.received_flag) >= 2:
                break
            time.sleep(0.1)

        # Check ROS received flags for both deliveries
        assert all(flag.data for flag in ros_listener.received_flag[-2:])

        browser.close()


def test_delivery_history_displayed(ros_listener):
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto("http://localhost:5000")

        page.select_option("#select-own-location", "2.51")
        page.select_option("#select-recipient-location", "2.56")
        page.click("#requestDelivery")

        # --- Verify loading ---
        load_input = page.locator("input[id^='loadPw_']").first
        task_id = load_input.get_attribute("id").replace("loadPw_", "")
        load_button = page.locator(f"button[onclick=\"verifyLoaded('{task_id}')\"]")


        load_input.fill("load251")
        load_button.click()
        recv_input = page.locator(f"#recvPw_{task_id}")
        recv_button = page.locator("button:has-text('Verify Receive')")

        recv_input.fill("receive256")
        recv_button.click()

        # Warten bis Ergebnis erscheint
        page.wait_for_selector("#deliverySummary", timeout=10000)
        text = page.text_content("#deliverySummary")
        assert "last delivery" in text.lower()
        assert "2.51" in text.lower()
        assert "2.56" in text.lower()

        browser.close()
#
def test_logfile_created(ros_listener):
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto("http://localhost:5000")

        page.select_option("#select-own-location", "2.51")
        page.select_option("#select-recipient-location", "2.56")
        page.click("#requestDelivery")

        page.wait_for_timeout(1000)
        # --- Verify loading ---
        load_input = page.locator("input[id^='loadPw_']")
        load_button = page.locator("button:has-text('Verify Load')")
        task_id = load_input.get_attribute("id").replace("loadPw_", "")

        load_input.fill("load251")
        load_button.click()
        recv_input = page.locator(f"#recvPw_{task_id}")
        recv_button = page.locator("button:has-text('Verify Receive')")

        recv_input.fill("receive256")
        recv_button.click()

        dialog_message = {}
        def handle_dialog(dialog):
            dialog_message['text'] = dialog.message
            dialog.dismiss()

        page.on("dialog", handle_dialog)
        browser.close()
    # Build path relative to the *current working directory*
    logs_dir = os.path.join(os.getcwd(), "logs")
    print("log path", logs_dir)
    logfiles = glob.glob(os.path.join(logs_dir, "deliveries_*.log"))
    assert logfiles, f"Keine Logdatei gefunden im Ordner: {logs_dir}"

    latest = max(logfiles, key=os.path.getmtime)
    with open(latest, encoding="utf-8") as f:
        content = f.read()

    assert "Start: 2.51" in content or "Start:" in content
    assert "Ziel:" in content
    assert re.search(r"Dauer: \d+s", content)

def test_sender_notification_alert(ros_listener):
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto("http://localhost:5000")

        dialog_message = {}

        def handle_dialog(dialog):
            dialog_message['text'] = dialog.message
            dialog.dismiss()

        page.once("dialog", handle_dialog)

        pub = ros_listener.create_publisher(String, "/sender_notification", 10)
        msg = String()
        msg.data = "Test: Sender has been notified"
        pub.publish(msg)
        page.wait_for_timeout(1000)


        page.wait_for_timeout(2000)

        assert "sender" in dialog_message['text'].lower()
        browser.close()


def test_receiver_notification_alert(ros_listener):
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto("http://localhost:5000")

        dialog_message = {}

        def handle_dialog(dialog):
            dialog_message['text'] = dialog.message
            dialog.dismiss()

        page.once("dialog", handle_dialog)

        pub = ros_listener.create_publisher(String, "/receiver_notification", 10)
        msg = String()
        msg.data = "Test: Receiver has been notified"
        pub.publish(msg)
        page.wait_for_timeout(1000)

        page.wait_for_timeout(2000)

        assert "receiver" in dialog_message['text'].lower()
        browser.close()

# def wait_for_server(url="http://localhost:5000", timeout=30):
#     """Polls until the server responds with 200 or times out."""
#     start = time.time()
#     while time.time() - start < timeout:
#         try:
#             r = requests.get(url)
#             if r.status_code == 200:
#                 return
#         except Exception:
#             pass
#         time.sleep(0.5)
#     raise TimeoutError(f"Server at {url} did not respond within {timeout}s")
#
#
# def wait_for_verification(page, regex, timeout=10000):
#     """Polls #verificationMessage until the text matches the regex or timeout occurs."""
#     start = time.time()
#     while time.time() - start < timeout / 1000:
#         text = page.text_content("#verificationMessage")
#         if text and re.search(regex, text, re.IGNORECASE):
#             return text
#         time.sleep(0.1)
#     raise TimeoutError(f"Timed out waiting for verification message matching '{regex}'")
#
#
# def test_delivery_and_verification():
#     # --- Ensure server is ready ---
#     wait_for_server("http://localhost:5000", timeout=30)
#
#     with sync_playwright() as p:
#         browser = p.chromium.launch(headless=True)
#         page = browser.new_page()
#
#         page.goto("http://localhost:5000")
#
#         # --- Submit delivery request ---
#         page.select_option("#select-own-location", "2.51")
#         page.select_option("#select-recipient-location", "2.56")
#         page.click("button:has-text('Request Delivery')")
#
#         # Wait for the delivery task to appear in the DOM
#         page.wait_for_selector("#activeDeliveries div", timeout=5000)
#
#         # --- Verify loading ---
#         load_input = page.locator("input[id^='loadPw_']")
#         load_button = page.locator("button:has-text('Verify Load')")
#         task_id = load_input.get_attribute("id").replace("loadPw_", "")
#
#         load_input.fill("load251")
#         load_button.click()
#
#         msg_text = wait_for_verification(page, r"loading verified")
#         assert "loading verified" in msg_text.lower()
#
#         # --- Verify receiving ---
#         recv_input = page.locator(f"#recvPw_{task_id}")
#         recv_button = page.locator(f"button:has-text('Verify Receive')")
#
#         recv_input.fill("receive256")
#         recv_button.click()
#
#         msg_text = wait_for_verification(page, r"receiving verified")
#         assert "receiving verified" in msg_text.lower()
#
#         browser.close()
#
#
# def test_delivery_and_verification2():
#     # --- Ensure server is ready ---
#     wait_for_server("http://localhost:5000", timeout=30)
#
#     with sync_playwright() as p:
#         browser = p.chromium.launch(headless=True)
#         page = browser.new_page()
#
#         page.goto("http://localhost:5000")
#
#         # --- Submit delivery request ---
#         page.select_option("#select-own-location", "2.51")
#         page.select_option("#select-recipient-location", "2.56")
#         page.click("button:has-text('Request Delivery')")
#
#         # Wait for the delivery task to appear in the DOM
#         page.wait_for_selector("#activeDeliveries div", timeout=10000)
#
#         # --- Debug: Print the active deliveries HTML ---
#         deliveries_html = page.inner_html("#activeDeliveries")
#         print("Active Deliveries HTML:", deliveries_html)
#
#         # --- Verify loading ---
#         load_input = page.locator("input[id^='loadPw_']").first
#         load_button = page.locator("button:has-text('Verify Load')").first
#
#         # Get task ID more reliably
#         task_id = load_input.get_attribute("id").replace("loadPw_", "")
#         print(f"Task ID: {task_id}")
#
#         load_input.fill("load251")
#         load_button.click()
#
#         msg_text = wait_for_verification(page, r"loading verified")
#         assert "loading verified" in msg_text.lower()
#         print("Loading verified successfully")
#
#         # --- Verify receiving ---
#         # Wait a bit for the UI to update after loading verification
#         page.wait_for_timeout(1000)
#
#         # More reliable way to locate receiving elements
#         recv_input = page.locator(f"input#recvPw_{task_id}")
#         recv_button = page.locator(f"button:has-text('Verify Receive')").first
#
#         # Debug: Check if elements exist
#         print(f"Receive input exists: {recv_input.count() > 0}")
#         print(f"Receive button exists: {recv_button.count() > 0}")
#
#         recv_input.fill("receive256")
#         recv_button.click()
#
#         # Debug: Check what's happening after clicking
#         page.wait_for_timeout(1000)
#         current_message = page.text_content("#verificationMessage")
#         print(f"Current verification message: {current_message}")
#
#         msg_text = wait_for_verification(page, r"receiving verified")
#         assert "receiving verified" in msg_text.lower()
#         print("Receiving verified successfully")
#
#         browser.close()

def test_delivery_and_verification(ros_listener):
    import time, re
    from playwright.sync_api import sync_playwright

    def wait_for_verification(page, regex, timeout=10000):
        """Polls #verificationMessage until the text matches the regex or timeout occurs."""
        start = time.time()
        while time.time() - start < timeout / 1000:
            text = page.text_content("#verificationMessage")
            if text and re.search(regex, text, re.IGNORECASE):
                return text
            time.sleep(0.1)
        raise TimeoutError(f"Timed out waiting for verification message matching '{regex}'")

    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page()
        page.goto("http://localhost:5000")

        # Dismiss all popups globally
        page.on("dialog", lambda dialog: dialog.dismiss())

        # --- Submit delivery request ---
        page.select_option("#select-own-location", "2.51")
        page.select_option("#select-recipient-location", "2.56")
        page.click("button:has-text('Request Delivery')")

        page.wait_for_selector("#activeDeliveries div", timeout=5000)

        # --- Verify loading ---
        load_input = page.locator("input[id^='loadPw_']")
        load_button = page.locator("button:has-text('Verify Load')")
        task_id = load_input.get_attribute("id").replace("loadPw_", "")

        load_input.fill("load251")
        load_button.click()

        msg_text = wait_for_verification(page, r"loading verified")
        assert "loading verified" in msg_text.lower()

        # --- Verify receiving ---
        recv_input = page.locator(f"#recvPw_{task_id}")
        recv_button = page.locator("button:has-text('Verify Receive')")

        recv_input.fill("receive256")
        recv_button.click()

        msg_text = wait_for_verification(page, r"receiving verified")
        assert "receiving verified" in msg_text.lower()
        browser.close()



