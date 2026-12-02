import { APIImpl, ConfigLayout, Group } from "../types";
import * as utils from "../utils";
import * as cache from "../cache";

const FETCH_URL = "https://api.pluralkit.me/v2/";
const FETCH_TEMPLATE = Object.freeze({
    auth: {
        headerName: "Authorization",
        token: ""
    }
});

// === TYPES ==============================================

interface MemberMessage {
    uuid: string;
    name: string;
    display_name?: string;
    // FF00FF (no #)
    color?: string;
    pronouns?: string;
    avatar_url?: string;
}

interface SystemMessage {
    uuid: string;
    name: string;
}

interface SwitchMessage {
    id: string;
    // an ISO string ??? (YYYY-MM-DDTHH:mm:ss.sssZ)
    timestamp: string;
    // either ids (5-6 char identifier) or member msgs
    members: string[] | MemberMessage[];
}

interface GroupMessage {
    uuid: string;
    name: string;
    color?: string;
}

// === SIMPLE GET STUFF ===================================

async function fetchGetUID() {
    const { jsonData } = await utils.fetch<SystemMessage>({
        ...FETCH_TEMPLATE,
        url: FETCH_URL + "systems/@me",
        method: "GET"
    });

    return jsonData?.uuid ?? "";
}

async function fetchGetAllFrontables(uid: string) {
    const { jsonData } = await utils.fetch<MemberMessage[]>({
        ...FETCH_TEMPLATE,
        url: FETCH_URL + `systems/${uid}/members`,
        method: "GET"
    });

    if (!jsonData) {
        return [];
    }

    return jsonData.map(msg => ({
        name: msg.name,
        color: (msg.color) ? `#${msg.color}` : undefined,
        pronouns: msg.pronouns,
        avatarUrl: msg.avatar_url,
        archived: false,
        apiUid: msg.uuid,
        hash: utils.genHash(msg.uuid),
        isCustom: false
    }));
}

async function fetchGetCurrentFronters(uid: string) {
    const { jsonData } = await utils.fetch<SwitchMessage>({
        ...FETCH_TEMPLATE,
        url: FETCH_URL + `systems/${uid}/fronters`,
        method: "GET"
    });

    if (!jsonData) {
        return [];
    }

    const cachedMembers = cache.getCurrentFronts();

    return jsonData.members.map(member => {
        if (typeof member !== "object") {
            return undefined;
        }

        const frontableApiUid = member.uuid;
        const frontableHash = utils.genHash(member.uuid);
        let startTime = new Date(jsonData.timestamp).getTime();

        // use time from previous entry if fronter was already fronting
        //   (pluralKit doesn't have unique per-fronter times, 
        //   just total time for entire entry for everyone, so i'm
        //   tryna emulate that here by summing up previous entries)
        const cachedMember = cachedMembers?.find(m => m.frontableHash === frontableHash);
        if (cachedMember?.startTime) {
            startTime = cachedMember.startTime;
        }

        return { frontableApiUid, frontableHash, startTime };
    }).filter(e => e !== undefined);
}

async function fetchGetGroups(uid: string) {
    const { jsonData } = await utils.fetch<GroupMessage[]>({
        ...FETCH_TEMPLATE,
        url: FETCH_URL + `systems/${uid}/groups`,
        method: "GET"
    });

    if (!jsonData) {
        return [];
    }

    let groups: Group[] = [];

    // for every found group, fetch their members 
    //   (and async await for all of them to be done in parallel)
    await Promise.all(jsonData.map(async (groupMsg) => {
        const { jsonData } = await utils.fetch<MemberMessage[]>({
            ...FETCH_TEMPLATE,
            url: FETCH_URL + `groups/${groupMsg.uuid}/members`,
            method: "GET"
        });

        if (jsonData) {
            const group: Group = {
                id: groupMsg.uuid,
                name: groupMsg.name,
                color: groupMsg.color,
                parent: "",
                memberHashes: jsonData.map(m => utils.genHash(m.uuid)),
            };

            groups.push(group);
        }
    }));

    return groups;
}

// === POST STUFF =========================================

async function fetchSetCurrentFronters(uid: string, toAddApiUids: string[]) {
    const { jsonData } = await utils.fetch<SwitchMessage>({
        ...FETCH_TEMPLATE,
        url: FETCH_URL + `systems/${uid}/switches`,
        method: "POST",
        body: {
            members: toAddApiUids,
        }
    });

    if (!jsonData) {
        return undefined;
    }

    const members = jsonData.members as MemberMessage[];
    const cachedMembers = cache.getCurrentFronts();

    return members.map(m => {
        const frontableApiUid = m.uuid;
        const frontableHash = utils.genHash(m.uuid);
        let startTime = new Date(jsonData.timestamp).getTime();

        // use time from previous entry if fronter was already fronting
        //   (pluralKit doesn't have unique per-fronter times, 
        //   just total time for entire entry for everyone, so i'm
        //   tryna emulate that here by summing up previous entries)
        const cachedMember = cachedMembers?.find(cm => cm.frontableHash === frontableHash);
        if (cachedMember?.startTime) {
            startTime = cachedMember.startTime;
        }

        return { frontableApiUid, frontableHash, startTime };
    });
}

// === CONFIG STUFF =======================================

const CONFIG_LAYOUT: ConfigLayout = Object.freeze({
    tokenField: {
        label: "PluralKit Token - REQUIRED FOR APP TO WORK!",
        description: "Can be found with the [[ <em>pk;token</em> ]] command!"
    },
});

// TODO: figure out PK webhooks? you can use them to get similar functionality to a socket

// === IMPL ASSEMBLING ====================================

const IMPL: APIImpl = Object.freeze({
    name: "PluralKit",
    setToken: (token: string) => FETCH_TEMPLATE.auth.token = token,
    endpoints: {
        fetchGetUID,
        fetchGetAllFrontables,
        fetchGetCurrentFronters,
        fetchGetGroups,
        fetchSetCurrentFronters,
    },
    configLayout: CONFIG_LAYOUT,
});

export default IMPL;
