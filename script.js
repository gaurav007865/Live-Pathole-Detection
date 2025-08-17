class PotholeDetectionSystem {
    constructor() {
        this.videoElement = document.getElementById('videoElement');
        this.canvasElement = document.getElementById('canvasElement');
        this.overlay = document.getElementById('overlay');
        this.status = document.getElementById('status');
        
        this.startBtn = document.getElementById('startBtn');
        this.stopBtn = document.getElementById('stopBtn');
        this.captureBtn = document.getElementById('captureBtn');
        
        this.potholeCount = document.getElementById('potholeCount');
        this.confidence = document.getElementById('confidence');
        this.processingTime = document.getElementById('processingTime');
        this.detectionList = document.getElementById('detectionList');
        
        this.sensitivity = document.getElementById('sensitivity');
        this.sensitivityValue = document.getElementById('sensitivityValue');
        this.updateInterval = document.getElementById('updateInterval');
        
        this.stream = null;
        this.isDetecting = false;
        this.detectionInterval = null;
        this.potholeCountValue = 0;
        this.detections = [];
        
        this.initializeEventListeners();
        this.initializeCamera();
    }
    
    initializeEventListeners() {
        this.startBtn.addEventListener('click', () => this.startDetection());
        this.stopBtn.addEventListener('click', () => this.stopDetection());
        this.captureBtn.addEventListener('click', () => this.captureImage());
        
        this.sensitivity.addEventListener('input', (e) => {
            this.sensitivityValue.textContent = e.target.value + '%';
        });
        
        this.updateInterval.addEventListener('change', (e) => {
            if (this.isDetecting) {
                this.restartDetection();
            }
        });
    }
    
    async initializeCamera() {
        try {
            this.stream = await navigator.mediaDevices.getUserMedia({
                video: {
                    width: { ideal: 1280 },
                    height: { ideal: 720 },
                    facingMode: 'environment'
                }
            });
            
            this.videoElement.srcObject = this.stream;
            this.status.textContent = 'Camera Ready';
            this.status.style.color = '#4CAF50';
            
        } catch (error) {
            console.error('Error accessing camera:', error);
            this.status.textContent = 'Camera Error';
            this.status.style.color = '#f44336';
            this.showNotification('Camera access denied. Please allow camera permissions.', 'error');
        }
    }
    
    startDetection() {
        if (!this.stream) {
            this.showNotification('Camera not available', 'error');
            return;
        }
        
        this.isDetecting = true;
        this.startBtn.disabled = true;
        this.stopBtn.disabled = false;
        this.status.textContent = 'Detecting...';
        this.status.style.color = '#2196F3';
        
        const interval = parseInt(this.updateInterval.value);
        this.detectionInterval = setInterval(() => {
            this.processFrame();
        }, interval);
        
        this.showNotification('Pothole detection started', 'success');
    }
    
    stopDetection() {
        this.isDetecting = false;
        this.startBtn.disabled = false;
        this.stopBtn.disabled = true;
        this.status.textContent = 'Stopped';
        this.status.style.color = '#666';
        
        if (this.detectionInterval) {
            clearInterval(this.detectionInterval);
            this.detectionInterval = null;
        }
        
        this.showNotification('Pothole detection stopped', 'info');
    }
    
    restartDetection() {
        if (this.isDetecting) {
            this.stopDetection();
            setTimeout(() => this.startDetection(), 100);
        }
    }
    
    async processFrame() {
        const startTime = performance.now();
        
        try {
            // Capture current frame
            const context = this.canvasElement.getContext('2d');
            this.canvasElement.width = this.videoElement.videoWidth;
            this.canvasElement.height = this.videoElement.videoHeight;
            context.drawImage(this.videoElement, 0, 0);
            
            // Convert canvas to blob for processing
            const blob = await new Promise(resolve => {
                this.canvasElement.toBlob(resolve, 'image/jpeg', 0.8);
            });
            
            // Simulate pothole detection (replace with actual C++ backend call)
            const detectionResult = await this.detectPotholes(blob);
            
            const processingTime = Math.round(performance.now() - startTime);
            this.processingTime.textContent = processingTime + 'ms';
            
            if (detectionResult.detected) {
                this.handlePotholeDetection(detectionResult);
            }
            
        } catch (error) {
            console.error('Error processing frame:', error);
            this.status.textContent = 'Processing Error';
            this.status.style.color = '#f44336';
        }
    }
    
    async detectPotholes(imageBlob) {
        // This is a simulation - replace with actual C++ backend integration
        // In a real system, you would send the image to your C++ backend
        
        return new Promise((resolve) => {
            setTimeout(() => {
                // Simulate detection with random results
                const random = Math.random();
                const sensitivity = parseInt(this.sensitivity.value) / 100;
                
                if (random < sensitivity * 0.3) { // 30% chance of detection based on sensitivity
                    resolve({
                        detected: true,
                        confidence: Math.round((random + 0.5) * 100),
                        location: { x: Math.random() * 100, y: Math.random() * 100 },
                        size: Math.random() * 50 + 10
                    });
                } else {
                    resolve({
                        detected: false,
                        confidence: 0
                    });
                }
            }, Math.random() * 100 + 50); // Simulate processing time
        });
    }
    
    handlePotholeDetection(result) {
        this.potholeCountValue++;
        this.potholeCount.textContent = this.potholeCountValue;
        this.confidence.textContent = result.confidence + '%';
        
        // Add to detection list
        const detection = {
            time: new Date(),
            confidence: result.confidence,
            location: result.location,
            size: result.size
        };
        
        this.detections.unshift(detection);
        if (this.detections.length > 10) {
            this.detections.pop();
        }
        
        this.updateDetectionList();
        this.showNotification(`Pothole detected! Confidence: ${result.confidence}%`, 'success');
        
        // Visual feedback
        this.overlay.classList.add('detection-alert');
        setTimeout(() => {
            this.overlay.classList.remove('detection-alert');
        }, 500);
    }
    
    updateDetectionList() {
        if (this.detections.length === 0) {
            this.detectionList.innerHTML = '<div class="no-detections">No potholes detected yet</div>';
            return;
        }
        
        this.detectionList.innerHTML = this.detections.map(detection => `
            <div class="detection-item">
                <div class="detection-time">${detection.time.toLocaleTimeString()}</div>
                <div class="detection-confidence">Confidence: ${detection.confidence}%</div>
                <div>Location: (${detection.location.x.toFixed(1)}, ${detection.location.y.toFixed(1)})</div>
                <div>Size: ${detection.size.toFixed(1)}px</div>
            </div>
        `).join('');
    }
    
    async captureImage() {
        try {
            const context = this.canvasElement.getContext('2d');
            this.canvasElement.width = this.videoElement.videoWidth;
            this.canvasElement.height = this.videoElement.videoHeight;
            context.drawImage(this.videoElement, 0, 0);
            
            // Create download link
            const link = document.createElement('a');
            link.download = `pothole-capture-${Date.now()}.jpg`;
            link.href = this.canvasElement.toDataURL('image/jpeg', 0.8);
            link.click();
            
            this.showNotification('Image captured and downloaded', 'success');
        } catch (error) {
            console.error('Error capturing image:', error);
            this.showNotification('Error capturing image', 'error');
        }
    }
    
    showNotification(message, type = 'info') {
        // Create notification element
        const notification = document.createElement('div');
        notification.className = `notification notification-${type}`;
        notification.textContent = message;
        
        // Style the notification
        Object.assign(notification.style, {
            position: 'fixed',
            top: '20px',
            right: '20px',
            padding: '15px 20px',
            borderRadius: '5px',
            color: 'white',
            fontWeight: '600',
            zIndex: '1000',
            transform: 'translateX(100%)',
            transition: 'transform 0.3s ease',
            maxWidth: '300px'
        });
        
        // Set background color based on type
        const colors = {
            success: '#4CAF50',
            error: '#f44336',
            info: '#2196F3',
            warning: '#ff9800'
        };
        notification.style.backgroundColor = colors[type] || colors.info;
        
        document.body.appendChild(notification);
        
        // Animate in
        setTimeout(() => {
            notification.style.transform = 'translateX(0)';
        }, 100);
        
        // Remove after 3 seconds
        setTimeout(() => {
            notification.style.transform = 'translateX(100%)';
            setTimeout(() => {
                if (notification.parentNode) {
                    notification.parentNode.removeChild(notification);
                }
            }, 300);
        }, 3000);
    }
    
    // Method to integrate with C++ backend
    async sendToBackend(imageData) {
        try {
            // Create FormData to send image
            const formData = new FormData();
            formData.append('image', imageData);
            formData.append('sensitivity', this.sensitivity.value);
            
            // Send to C++ backend (adjust URL as needed)
            const response = await fetch('http://localhost:8080/detect', {
                method: 'POST',
                body: formData
            });
            
            if (!response.ok) {
                throw new Error(`HTTP error! status: ${response.status}`);
            }
            
            return await response.json();
        } catch (error) {
            console.error('Error sending to backend:', error);
            throw error;
        }
    }
}

// Initialize the system when page loads
document.addEventListener('DOMContentLoaded', () => {
    new PotholeDetectionSystem();
});

// Add some utility functions for debugging
window.potholeSystem = {
    simulateDetection: () => {
        // Simulate a pothole detection for testing
        const event = new CustomEvent('simulateDetection');
        document.dispatchEvent(event);
    },
    
    getStats: () => {
        return {
            potholeCount: document.getElementById('potholeCount').textContent,
            confidence: document.getElementById('confidence').textContent,
            processingTime: document.getElementById('processingTime').textContent
        };
    }
};
