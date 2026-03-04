function createObserver(){
    const observer = new MutationObserver(mutations => {
        for (const mutation of mutations) {
            for (const node of mutation.addedNodes) {
                processNode(node);
            }
        }
    });

    observer.observe(document.body, {
        childList: true,
        subtree: true
    });
}

function processNode(node){
    if (!isValidNode(node)) {
        return;
    }
    
    let uuid = crypto.randomUUID();
    node.setAttribute("data-uuid", uuid);
    window.alertNewChatMessage(uuid);
}

function isValidNode(node) {
    const chatLineClass = "chat_line";
    return node.nodeType === Node.ELEMENT_NODE && node.classList && node.classList.contains(chatLineClass);
}



createObserver();