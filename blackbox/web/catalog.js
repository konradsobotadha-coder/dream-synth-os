// SPDX-License-Identifier: GPL-3.0-only
import { sha256hex, verifyPackage } from "./pxpkg.js";
import {prepareDreamFactory} from "./dream-factory.js";

// Publish the newest build first.
const archivedModern = "m12-modern-01";
// tools/stage_firmware.py inserts immutable release entries from the firmware header.
const release = (version, digest) => ({version, digest, title:(version.startsWith("0.9.6-dream.")?"Dream Synth OS "+version.split("dream.")[1]:"Previous firmware "+version), series:"M12", paired:true});
const builds = [
  {...release("0.9.6-dream.0.9.2-beta", "8d2dcef74737c9c184a45dd266ed1d1a593c9e0f59c9eb3ae7e1c7513b797dee"), displayLabel:"Dream Synth OS 0.9.2-beta"},
];
export const defaultVersion = builds[0].version;
export const rollbackVersion = "0.9.4";
// Only an exact, explicit version link can select rollback or testing.
const testing = [
  {...release("0.9.6-dream.0.9.0-beta.2", "99b7523c5119b06026da5e1ca534d6c7f35feefbeade69045a910939f46147d6"), displayLabel:"Dream Synth OS 0.9.0-beta.2"},
  {...release("0.9.6-dream.0.9.0-beta.1", "9ba5417044981f1bc2da47f2d0699b1ef7d273e8decf90b346a24ea1dbbadb3a"), displayLabel:"Dream Synth OS 0.9.0-beta.1"},
  {...release("0.9.6-dream.0.7.1", "881f635f7a356a67e7d4b66ccf6fa28ed44e2169dd001911e056348c90405411"), displayLabel:"Dream Synth OS 0.7.1-alpha"},
  {...release("0.9.6-dream.0.7.0", "29e5259fd62862335d5bb2f4ea9962ab9d6c594869649d3d16a386eeb8044a77"), displayLabel:"Dream Synth OS 0.7.0-alpha"},
  {...release("0.9.6-dream.0.6.2", "a5ca96dc03f705376274c69fe9d9d6034c8a3d3cda66bcb588270078e509dc2e"), displayLabel:"Dream Synth OS 0.6.2-alpha"},
];
export const installerVersion = requested =>
  requested === rollbackVersion ? rollbackVersion :
    testing.find(entry => entry.version === requested)?.version ?? defaultVersion;
const archivedPairs = {
  "0.9.6": [
    {...release("0.9.6", "e44ac1dc557a9e4a47b1780e803788b8bbafcd128f2a60d1648e674af4d7454d"),
      manifest:"manifest-f6224d7764ba.json"},
  ],
  "0.9.3": [
    {...release("0.9.3", "9032b76678d27ee254f9756e6237e591851c9619ddf0aa2eaa1d417d6de21148"),
      manifest:"manifest-b7e06875a5f1.json"},
  ],
  "0.8.9": [
    {...release("0.8.9", "e910b4775cf103ccef46be608e8ca8f721d157a78727db50dd5415eced183245"),
      manifest:"manifest-d6abd858b1d0.json"},
    {...release("0.8.9", "0f1630392d42b4f6880380d526744cff793530f1bdb8b17d263b8d1b49e63016"),
      manifest:"manifest-120b31202a92.json"},
  ],
};
export function archivedBuildCount(version) { return archivedPairs[version]?.length ?? 0; }

async function getBytes(url) {
  const response = await fetch(url, { cache: "no-store" });
  if (!response.ok) throw new Error("Could not load " + url + " — HTTP " + response.status);
  return new Uint8Array(await response.arrayBuffer());
}

export async function loadBuild(version, modern=false, previous=0) {
  if (version==="0.9.5") throw Error("Withdrawn firmware build");
  let build = previous && archivedBuildCount(version) ? archivedPairs[version][previous-1] :
    builds.find(entry => entry.version === version) ?? testing.find(entry => entry.version === version);
  if (!build) {
    const {archive} = await import("./firmware-archive.js?v=archive4-"+defaultVersion);
    build = archive(release, archivedModern).find(entry => entry.version === version);
  }
  if (!build) throw new Error("Unknown firmware build");
  if (modern && build.modern) return {...await loadBuild(build.modern), selection:version};
  const dir = "./firmware/" + version + "/";
  const manifest = await getBytes(dir + (build.manifest ?? "manifest.json"));
  if (await sha256hex(manifest) !== build.digest) throw new Error("Manifest SHA-256 mismatch");
  const meta = JSON.parse(new TextDecoder().decode(manifest));
  const { packages } = meta;
  const label=meta.displayLabel ?? build.displayLabel ?? ("Previous firmware "+version);
  const dream=version.startsWith("0.9.6-dream.");
  if(dream && (meta.dreamFactory?.file!=="factory.json" || !/^[a-f0-9]{64}$/.test(meta.dreamFactory.sha256))) throw Error("Missing Dream factory kit");
  const factoryKit=dream ? await prepareDreamFactory(await getBytes(dir+meta.dreamFactory.file),meta.dreamFactory.sha256) : null;
  // Stock MIDI has no trustworthy physical profile. Defer the only FWSC
  // request until the staged backup reveals the native JLFS boundary.
  if (modern===null) {
    if (version!==installerVersion(version) || meta.version!==version || !build.paired || packages.length!==2 ||
        !packages.every(entry=>entry.layout==="LIB6")) throw Error("Invalid factory release");
    return {version,selection:version,build:meta.build,label,displayLabel:meta.displayLabel??label,layout:"LIB6",llfxAbi:meta.llfxAbi,factoryKit,packageFor:modern=>load(modern)};
  }
  return load(modern);

  async function load(modern) {
    const profile = modern ? "Modern" : "Legacy";
    const entry = build.paired ? packages.find(p => p.profile === profile) : packages[0];
    if (build.paired && (meta.product !== "COMPUTE" || meta.version !== version ||
        packages.length !== 2 || entry?.protocolId !== "BlackBox_"+((entry?.layout==="LIB6" ? 976 : 974)+Number(modern))))
      throw Error("Inconsistent firmware profile");
    const pkg = await verifyPackage(await getBytes(dir + entry.file), entry);
    return { ...pkg, label, displayLabel: build.modern || version===archivedModern ? "Previous experimental firmware" : build.displayLabel ?? label, sha256: entry.sha256,
      version, selection:version, file:entry.file, profile:entry.profile, llfxAbi:meta.llfxAbi, build:meta.build, factoryKit };
  }
}
