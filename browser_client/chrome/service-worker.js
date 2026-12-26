const NATIVE_HOST_NAME = "dev.vitanov.playback_pedals"

const port = chrome.runtime.connectNative(NATIVE_HOST_NAME);
const lastUrlByTab = new Map();

const sendCommandToTab = async (tabId, command) => {
  try {
    await chrome.tabs.sendMessage(tabId, { command });
  } catch (error) {
    console.debug(`Could not send ${command} to tab ${tabId}.`, error);
  }
};

const forwardCommandToActiveTab = async (message) => {
  if (message?.command !== "TOGGLE_LOOP") {
    console.warn("Ignoring unsupported native host message.", message);
    return;
  }

  try {
    const [tab] = await chrome.tabs.query({
      active: true,
      lastFocusedWindow: true
    });

    if (tab?.id === undefined) {
      console.warn("No active tab to send the command to.");
      return;
    }

    await sendCommandToTab(tab.id, message.command);
  } catch (error) {
    console.error("Could not forward the native host command to the active tab.", error);
  }
};

const refreshVideoForUrl = (tabId, url) => {
  if (!url || lastUrlByTab.get(tabId) === url) {
    return;
  }
  lastUrlByTab.set(tabId, url);

  if (url.startsWith("https://www.youtube.com/")) {
    void sendCommandToTab(tabId, "REFRESH_VIDEO");
  }
};

chrome.tabs.onUpdated.addListener((tabId, changeInfo) => {
  if (changeInfo.url) {
    refreshVideoForUrl(tabId, changeInfo.url);
  }
});

chrome.webNavigation.onHistoryStateUpdated.addListener((details) => {
  refreshVideoForUrl(details.tabId, details.url);
});

chrome.webNavigation.onReferenceFragmentUpdated.addListener((details) => {
  refreshVideoForUrl(details.tabId, details.url);
});

chrome.tabs.onRemoved.addListener((tabId) => {
  lastUrlByTab.delete(tabId);
});

port.onMessage.addListener((message) => {
  void forwardCommandToActiveTab(message);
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