console.debug("Playback Pedals content script loaded.");

const NATIVE_HOST_NAME = "dev.vitanov.playback_pedals"

var port = browser.runtime.connectNative(NATIVE_HOST_NAME);

let videoElement = document.querySelector("video");

addEventListener("navigate", (e) => {
  videoElement = document.querySelector("video");
})

port.onMessage.addListener((msg) => {
  console.log('Received' + msg);
});
port.onDisconnect.addListener(() => {
  if (chrome.runtime.lastError) {
    console.error(
      'Disconnected due to error:',
      chrome.runtime.lastError.message
    );
  } else {
    console.log('Disconnected');
  }
});

/* 
 * Finds <video> element and pauses it
 * Should transfer between different HTML playback sources 
 */
const handleVideoPlayback = () => {
  if (!videoElement) {
    console.warn("No <video> element found on the page.");
    return;
  }
  if (videoElement.paused) {
     videoElement.play();
  } else {
    videoElement.pause();
  }
}

/* 
 * HANDOFF: 
 * Finish configuring the rest of the commands, specifcially handle loop
 * Are we correctly handign the video element? 
 * ESP32 logic - Reading pedals? I think so already
 * Pedals - screw to board, hook up to esp 
 */