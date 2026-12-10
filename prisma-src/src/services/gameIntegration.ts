import { useOStimStore } from '../store';
import { StoreState } from '../store/types';
import { ActiveMenu, AlignmentPayload, SearchResult, ThreadStatus, UISettings } from '../types';
import { convertScanCodeToJS } from '../utils/scanCodeMap';

export function setupGameIntegration(store: StoreState) {
    if (!store) {
        console.error("Store not initialized in game integration setup");
        return;
    }

    // Register synchronous callbacks
    window.updateNavigation = (navigationOptions: string | any[]) => {
        console.log("updateNavigation called with:", navigationOptions);
        const options = typeof navigationOptions === 'string'
            ? JSON.parse(navigationOptions)
            : navigationOptions;
        store.updateNavigationOptions(options);
    };

    window.updateOptions = (utilityOptions: string | any[]) => {
        console.log("updateOptions called with:", utilityOptions);
        const options = typeof utilityOptions === 'string'
            ? JSON.parse(utilityOptions)
            : utilityOptions;
        store.updateUtilityOptions(options);
    };

    window.updateControlButtonIcons = (icons: string | Record<string, string>) => {
        const parsed = typeof icons === 'string'
            ? JSON.parse(icons)
            : icons;
        store.updateControlButtonIcons(parsed);
    };

    window.updateKeys = (keys: string | any) => {
        const parsed = typeof keys === 'string'
            ? JSON.parse(keys)
            : keys;
        
        const convertedKeys: any = {};
        // Convert scan codes to JS key codes
        for (const key in parsed) {
            if (Object.prototype.hasOwnProperty.call(parsed, key)) {
                const val = parsed[key];
                if (Array.isArray(val)) {
                    convertedKeys[key] = val.map((code: number) => convertScanCodeToJS(code));
                } else {
                    convertedKeys[key] = convertScanCodeToJS(val);
                }
            }
        }
        
        console.log("updateKeys converted:", convertedKeys);
        store.updateKeys(convertedKeys);
    };

    window.updateSettings = (settings: string | UISettings) => {
        const parsed = typeof settings === 'string'
            ? JSON.parse(settings)
            : settings;
        console.log("updateSettings called with:", parsed);
        store.updateSettings(parsed);
    };

    window.updateSearchResults = (results: string | SearchResult[]) => {
        const parsed = typeof results === 'string'
            ? JSON.parse(results)
            : results;
        store.updateSearchResults(parsed);
    };

    window.updateAlignment = (payload: AlignmentPayload | string) => {
        const parsed = typeof payload === 'string'
            ? JSON.parse(payload)
            : payload;
        console.log("updateAlignment called with:", parsed);
        store.updateAlignment(parsed);
    };

    window.updateExcitements = (data: string | any[]) => {
        const actorsState = typeof data === 'string' ? JSON.parse(data) : data;
        store.updateActorsState(actorsState);
    };

    window.updateActorPortrait = (formId: number, dataUrl: string) => {
        store.updateActorPortrait(formId, dataUrl);
    };

    window.clearActorPortraits = () => {
        store.clearActorPortraits();
    };

    window.onActorOrgasm = (actorIndex: number) => {
        store.pinActorOrgasm(actorIndex);
    };

    window.updateThreadStatus = (status: ThreadStatus | string) => {
        const parsed = typeof status === 'string' ? JSON.parse(status) : status;
        store.updateThreadStatus(parsed);
    };

    window.showMenu = (menu: ActiveMenu) => {
        const recentStore = useOStimStore.getState()
        const currentMenu = recentStore.activeMenu;
        if(currentMenu == menu) {
            store.updateActiveMenu('navigation');
        } else {
            store.updateActiveMenu(menu);
        }
    };

    const SAME_CONTROL_DEBOUNCE_MS = 150;
    const CROSS_DIR_DEBOUNCE_MS = 60;

    const lastExecutedAt: Record<string, number> = {};
    let lastAnyDirectionalDiscreteAt = -Infinity;
    let repeatSuppressedForControl: string | null = null;

    window.handleControl = (control: string, isRepeat = false): boolean => {
        const lower = control.toLowerCase();
        if (lower === 'wheelup' || lower === 'wheeldown') {
            store.handleControlInput(control);
            return true;
        }

        if (isRepeat && repeatSuppressedForControl === lower) {
            return false;
        }

        const now = performance.now();
        const isDirectional = lower === 'up' || lower === 'down' || lower === 'left' || lower === 'right';
        const isDebouncedAction =
            isDirectional ||
            lower === 'yes' ||
            lower === 'no' ||
            lower === 'esc' ||
            lower === 'toggle' ||
            lower === 'tab';

        if (!isRepeat && isDebouncedAction) {
            const prevSame = lastExecutedAt[lower] ?? -Infinity;
            if (now - prevSame < SAME_CONTROL_DEBOUNCE_MS) {
                return false;
            }
            if (isDirectional && (now - lastAnyDirectionalDiscreteAt < CROSS_DIR_DEBOUNCE_MS)) {
                return false;
            }
        }

        if (!isRepeat) {
            repeatSuppressedForControl = null;
        }

        lastExecutedAt[lower] = now;
        if (!isRepeat && isDirectional) {
            lastAnyDirectionalDiscreteAt = now;
        }

        const prevFocusBlock = useOStimStore.getState().focusBlock;
        store.handleControlInput(control);
        if (useOStimStore.getState().focusBlock !== prevFocusBlock) {
            repeatSuppressedForControl = lower;
        }
        return true;
    };

    const clearHoldState = () => {
        repeatSuppressedForControl = null;
    };

    // Compatibility shims: hold-to-repeat is now event-driven (native key repeat / Skyrim ButtonEvent::IsHeld)
    // so a missed key-up can never leave a runaway JS interval active.
    window.handleControlStart = (control: string) => {
        window.handleControl(control, false);
    };

    window.handleControlEnd = () => {
        clearHoldState();
    };

    window.addEventListener('blur', clearHoldState);
    document.addEventListener('visibilitychange', () => {
        if (document.hidden) {
            clearHoldState();
        }
    });

    window.setMainBlockHidden = (hidden: boolean) => {
        store.setMainBlockHidden(Boolean(hidden));
    };

    window.setGameReady = () => {
        console.log("Game signaled it's ready");
        store.setGameReady();
    }
}
