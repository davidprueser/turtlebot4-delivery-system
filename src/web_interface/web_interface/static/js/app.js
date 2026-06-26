const socket = io();
let activeDeliveries = {};

function submitRequest() {
    const sender = document.getElementById('select-own-location').value;
    const recipient = document.getElementById('select-recipient-location').value;

    if (!sender || !recipient || sender === recipient) {
        alert("Please select valid different locations.");
        return;
    }

    socket.emit('delivery_request', { sender, recipient });
}

function verifyLoaded(task_id) {
    const pw = document.getElementById(`loadPw_${task_id}`).value;
    if (!pw) {
        showVerificationMessage('Please enter loading password', 'error');
        return;
    }
    socket.emit('verification', {
        task_id,
        status: "loaded",
        password: pw,
        room: activeDeliveries[task_id].sender
    });
}

function verifyReceived(task_id) {
    const pw = document.getElementById(`recvPw_${task_id}`).value;
    if (!pw) {
        showVerificationMessage('Please enter receiving password', 'error');
        return;
    }
    socket.emit('verification', {
        task_id,
        status: "received",
        password: pw,
        room: activeDeliveries[task_id].recipient
    });
}

function updateDeliveryListUI() {
    const container = document.getElementById('activeDeliveries');
    if (!container) return;

    container.innerHTML = '';
    const ids = Object.keys(activeDeliveries);
    ids.forEach(task_id => {
        const task = activeDeliveries[task_id];

        const wrapper = document.createElement('div');
        wrapper.style.border = '1px solid #ccc';
        wrapper.style.margin = '8px';
        wrapper.style.padding = '8px';
        wrapper.style.borderRadius = '5px';

        const statusClass = {
            'waiting_load': 'pending',
            'loaded': 'in-progress',
            'received': 'completed'
        }[task.status] || 'pending';

        wrapper.innerHTML = `
            <h4>${task.sender} → ${task.recipient} <span class="${statusClass}">[${task.status}]</span></h4>
            <p style="font-size:0.8em; color:#666;">Task ID: ${task.task_id}</p>
            <div style="margin:6px 0;">
                <input id="loadPw_${task.task_id}" type="password" placeholder="Loading password">
                <button class="btn"  onclick="verifyLoaded('${task.task_id}')">Verify Load</button>
            </div>
            <div style="margin:6px 0;">
                <input id="recvPw_${task.task_id}" type="password" placeholder="Receiving password">
                <button  class="btn"  onclick="verifyReceived('${task.task_id}')">Verify Receive</button>
            </div>
        `;

        container.appendChild(wrapper);
    });
}

function showVerificationMessage(message, type) {
    const element = document.getElementById('verificationMessage');
    if (!element) return;
    element.textContent = message;
    element.className = type;
    element.style.display = 'block';
}

// --- Socket Events ---
socket.on('delivery_created', function(task) {
    activeDeliveries[task.task_id] = task;
    updateDeliveryListUI();
});

socket.on('verification_success', function(data) {
    if (data.task_id && activeDeliveries[data.task_id]) {
        activeDeliveries[data.task_id].status = data.status || activeDeliveries[data.task_id].status;
    }
    showVerificationMessage(data.message, 'success');
    updateDeliveryListUI();
});

socket.on('verification_error', function(data) {
    showVerificationMessage(data.message, 'error');
});

socket.on('notify_sender', function(data) {
    alert(`Sender notification: ${data.message}`);
});

socket.on('notify_receiver', function(data) {
    alert(`Receiver notification: ${data.message}`);
});

socket.on('delivery_summary', function(data) {
    alert(`Delivery completed!\nFrom ${data.start} → ${data.target}\nDuration: ${data.duration}`);
    const delSum = document.getElementById('deliverySummary');
    if (delSum) {
        delSum.textContent = `Last delivery: ${data.start} → ${data.target} (${data.duration})`;
        delSum.style.display = 'block';
    }
});
