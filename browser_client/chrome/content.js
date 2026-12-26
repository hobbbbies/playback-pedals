console.debug("Playback Pedals content script loaded.");

let videoElement = document.querySelector("video");
let isRecordingLoop = false;
let loopStartTime = null;
let loopEndTime = null;

const handleLoopPlayback = () => {
  if (
    videoElement &&
    loopStartTime !== null &&
    loopEndTime !== null &&
    videoElement.currentTime >= loopEndTime
  ) {
    videoElement.currentTime = loopStartTime;
  }
};

const setVideoElement = () => {
  const nextVideoElement = document.querySelector("video");
  if (nextVideoElement === videoElement) {
    return;
  }

  videoElement?.removeEventListener("timeupdate", handleLoopPlayback);
  videoElement = nextVideoElement;
  videoElement?.addEventListener("timeupdate", handleLoopPlayback);
  isRecordingLoop = false;
  loopStartTime = null;
  loopEndTime = null;
};

videoElement?.addEventListener("timeupdate", handleLoopPlayback);

chrome.runtime.onMessage.addListener((message) => {
  if (message?.command === "TOGGLE_LOOP") {
    handleLoopToggle();
  } else if (message?.command === "TOGGLE_PLAYBACK") {
    handleVideoPlayback();
  } else if (message?.command === "REFRESH_VIDEO") {
    setVideoElement();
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

const handleLoopToggle = () => {
  setVideoElement();
  if (!videoElement) {
    console.warn("No <video> element found on the page.");
    return;
  }

  if (!isRecordingLoop) {
    loopStartTime = videoElement.currentTime;
    loopEndTime = null;
    isRecordingLoop = true;
    console.log(`Loop start set to ${loopStartTime}.`);
    return;
  }

  const endTime = videoElement.currentTime;
  isRecordingLoop = false;
  if (endTime <= loopStartTime) {
    loopStartTime = null;
    loopEndTime = null;
    console.warn("Loop end must be after the loop start.");
    return;
  }

  loopEndTime = endTime;
  console.log(`Loop end set to ${loopEndTime}.`);
}