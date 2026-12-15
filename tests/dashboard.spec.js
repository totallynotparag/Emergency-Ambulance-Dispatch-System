const { test, expect } = require("@playwright/test");
const { readFile } = require("node:fs/promises");
const path = require("node:path");
const { pathToFileURL } = require("node:url");

const url = pathToFileURL(path.resolve(__dirname, "../index.html")).href;
const storageKey = "dispatch-simulation-v1";

test.beforeEach(async ({ page }) => {
  // Each test gets a clean browser context. Listen before the first navigation.
  page.on("pageerror", error => { throw error; });
  await page.goto(url);
  await expect(page.locator("[data-road]")).toHaveCount(11);
});

async function report(page, location, priority = 1) {
  await page.selectOption("#loc", String(location));
  await page.selectOption("#pri", String(priority));
  await page.click("#add");
}

test("dispatch, reload, complete, and export the actual history row", async ({ page }) => {
  await report(page, 3);
  await expect(page.locator("#queue")).toContainText("Unit 101 to patient in 4 min → City Hospital");
  await page.click("#dispatch");
  await expect(page.locator("#history")).toContainText("In progress");
  await expect(page.locator("#fleet")).toContainText("Hospital → Market → City Hospital");
  await expect(page.locator("#roads .route")).toHaveCount(2);
  await page.reload();
  await expect(page.locator("#fleet")).toContainText("Busy until min 7");
  await expect(page.locator('[data-release="7"]')).toBeDisabled();
  await page.click("#advance");
  await expect(page.locator("#history")).toContainText("Completed");
  await expect(page.locator('[data-release="7"]')).toBeEnabled();
  await expect(page.locator("#roads .route")).toHaveCount(0);
  const download = page.waitForEvent("download");
  await page.click("#export");
  const file = await download;
  expect(file.suggestedFilename()).toBe("dispatch_history.csv");
  expect(await readFile(await file.path(), "utf8")).toBe(
    "id,location,priority,ambulance,hospital,status,wait,response,trip\n" +
    "1,Market,Critical,101,City Hospital,Completed,0,4,7"
  );
});

test("phone layout, theme, reduced motion and keyboard road controls", async ({ page }) => {
  await page.emulateMedia({ reducedMotion: "reduce" });
  await page.setViewportSize({ width: 320, height: 720 });
  await page.click("#theme");
  await report(page, 6);
  await page.click("#dispatch");
  await page.reload();
  await expect(page.locator("body")).toHaveClass("light");
  await expect(page.locator("#units animateMotion")).toHaveCount(0);
  await expect(page.locator("#roads .route")).not.toHaveCount(0);
  await expect(page.locator("#map")).toHaveAttribute("viewBox", "0 0 440 610");
  const road = page.locator('[data-road="0"]');
  await road.focus();
  await page.keyboard.press("Enter");
  await expect(road).toBeFocused();
  await expect(road).toHaveAttribute("aria-pressed", "true");
  await expect(page.locator("#toggle")).toHaveText("Reopen road");
  await page.keyboard.press("Space");
  await expect(road).toHaveAttribute("aria-pressed", "false");
  for (const width of [320, 375, 768, 1024, 1366]) {
    await page.setViewportSize({ width, height: 760 });
    expect(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth)).toBeTruthy();
    expect(await page.locator(".map-frame").evaluate(el => el.scrollWidth <= el.clientWidth)).toBeTruthy();
  }
});

test("capacity stops auto-run and releasing one occupied bed admits just one case", async ({ page }) => {
  for (let i = 0; i < 12; i++) await page.click("#add");
  await page.click("#run");
  await expect(page.locator("#history tr")).toHaveCount(10);
  await expect(page.locator("#queue [data-cancel]")).toHaveCount(2);
  await expect(page.locator("#queue")).toContainText("No free beds");
  await expect(page.locator("#run")).toBeDisabled();
  await page.reload();
  await page.click('[data-release="7"]');
  await page.click("#run");
  await expect(page.locator("#history tr")).toHaveCount(11);
  await expect(page.locator("#queue [data-cancel]")).toHaveCount(1);
  await expect(page.locator("#queue")).toContainText("#12");
});

test("editor follows road selection, validates input and restores changed travel time", async ({ page }) => {
  const minutes = page.locator("#minutes");
  await expect(minutes).toHaveValue("2");
  await page.selectOption("#road", "4");
  await expect(minutes).toHaveValue("1");
  for (const value of ["", "0", "1.5", "10001"]) {
    await minutes.fill(value);
    await page.click("#traffic");
    await expect(page.locator("#road-message")).toContainText("whole number");
    await expect(page.locator('[data-road="4"] text')).toHaveText("1");
  }
  await minutes.fill("12");
  await minutes.press("Enter");
  await page.reload();
  await page.selectOption("#road", "4");
  await expect(minutes).toHaveValue("12");
  await page.click('[data-road="5"] rect');
  await expect(page.locator("#road")).toHaveValue("5");
  await expect(minutes).toHaveValue("6");
  await expect(page.locator("#toggle")).toHaveText("Reopen road");
});

test("traffic and closures change future routes, leaving the active trip intact", async ({ page }) => {
  await report(page, 3);
  await page.click("#dispatch");
  await page.selectOption("#road", "1");
  await page.fill("#minutes", "10");
  await page.click("#traffic");
  await page.click("#toggle");
  await page.reload();
  await expect(page.locator('[data-road="1"]')).toHaveAttribute("aria-pressed", "true");
  await expect(page.locator('[data-road="1"] .route')).toHaveCount(1);
  await page.click("#advance");
  await expect(page.locator("#stats .stat").first().locator("strong")).toContainText("7");
  await report(page, 0);
  await expect(page.locator("#queue")).toContainText("Unit 102 to patient in 7 min");
  await page.selectOption("#road", "1");
  await page.click("#toggle");
  await page.fill("#minutes", "1");
  await page.click("#traffic");
  await expect(page.locator("#queue")).toContainText("Unit 101 to patient in 4 min");
});

test("unreachable cases keep priority and can resume after reopening a road", async ({ page }) => {
  for (const index of [7, 8]) await page.click(`[data-road="${index}"] rect`);
  await report(page, 6);
  await report(page, 3, 3);
  await expect(page.locator("#queue")).toContainText("No reachable bed");
  await page.click("#run");
  await expect(page.locator("#history tr")).toHaveCount(1);
  await expect(page.locator("#history")).toContainText("Market");
  await expect(page.locator("#queue")).toContainText("#1");
  await expect(page.locator("#dispatch")).toBeDisabled();
  await page.click('[data-road="7"] rect');
  await page.click("#dispatch");
  await expect(page.locator("#history tr").last()).toContainText("Residential Area");
});

test("priority, FIFO, cancellation, simultaneous arrivals and queue wait", async ({ page }) => {
  await report(page, 3, 3);
  await report(page, 3);
  await report(page, 3);
  await report(page, 5, 2);
  await page.click('[data-cancel="4"]');
  await page.click("#dispatch");
  await page.click("#dispatch");
  await expect(page.locator("#history tr td:first-child")).toHaveText(["#2", "#3"]);
  await expect(page.locator('[data-release="7"]')).toBeDisabled();
  await page.click("#advance");
  await expect(page.locator("#history tr td:nth-child(6)")).toHaveText(["Completed", "Completed"]);
  await page.click("#run");
  await expect(page.locator("#history tr td:first-child")).toHaveText(["#2", "#3", "#1"]);
  await expect(page.locator("#history tr").last().locator("td").nth(6)).toHaveText("7");
  await expect(page.locator("#analytics")).toContainText("6.0 min");
  await expect(page.locator("#analytics")).toContainText("2.3 min");
});

test("zero-minute trip holds a bed until arrival and cannot release twice", async ({ page }) => {
  await report(page, 0);
  await page.click("#dispatch");
  const release = page.locator('[data-release="0"]');
  await expect(release).toBeDisabled();
  await page.reload();
  await page.click("#advance");
  await expect(page.locator("#history tr td:last-child")).toHaveText("0");
  await release.click();
  await expect(release).toBeDisabled();
  await expect(page.locator("#hospitals")).toContainText("5/5 free");
});

test("all units busy gives an actionable reason and advances only to the earliest arrival", async ({ page }) => {
  for (const loc of [3, 5, 4, 1]) await report(page, loc);
  for (let i = 0; i < 3; i++) await page.click("#dispatch");
  await expect(page.locator("#queue")).toContainText("All units busy");
  await expect(page.locator("#dispatch")).toBeDisabled();
  await page.click("#advance");
  await expect(page.locator("#history tr td:nth-child(6)")).toHaveText(["In progress", "Completed", "In progress"]);
  await expect(page.locator("#dispatch")).toBeEnabled();
});

test("sample cases and reset confirmation preserve or clear all simulation data", async ({ page }) => {
  await page.click("#sample");
  await expect(page.locator("#queue [data-cancel]")).toHaveCount(5);
  await page.click("#dispatch");
  await page.click("#toggle");
  page.once("dialog", dialog => dialog.dismiss());
  await page.click("#reset");
  await expect(page.locator("#history tr")).toHaveCount(1);
  page.once("dialog", dialog => dialog.accept());
  await page.click("#reset");
  await page.reload();
  await expect(page.locator("#history tr")).toHaveCount(0);
  await expect(page.locator("#queue [data-cancel]")).toHaveCount(0);
  await expect(page.locator("#toggle")).toHaveText("Close road");
  await expect(page.locator("#export")).toBeDisabled();
  await expect(page.locator("#advance")).toBeDisabled();
});

test("broken or inconsistent snapshots never disable the simulation", async ({ page }) => {
  await report(page, 3);
  await page.click("#dispatch");
  const saved = await page.evaluate(key => JSON.parse(localStorage.getItem(key)), storageKey);
  saved.state.history = [];
  for (const raw of ["{", '{"version":1,"state":{"fleet":[]}}', JSON.stringify(saved)]) {
    await page.evaluate(([key, value]) => localStorage.setItem(key, value), [storageKey, raw]);
    await page.reload();
    await expect(page.locator("#storage-warning")).toBeVisible();
    await expect(page.locator("#advance")).toBeDisabled();
    expect(await page.evaluate(key => localStorage.getItem(key), storageKey)).toBe(raw);
  }
  await report(page, 3);
  await page.reload();
  await expect(page.locator("#storage-warning")).toBeHidden();
  await expect(page.locator("#queue")).toContainText("Market");
});

test("blocked browser storage falls back to an in-memory simulation", async ({ page }) => {
  await page.addInitScript(() => {
    Object.defineProperty(window, "localStorage", { get() { throw new Error("Storage disabled"); } });
  });
  await page.reload();
  await expect(page.locator("#storage-warning")).toContainText("unavailable");
  await report(page, 3);
  await page.click("#run");
  await expect(page.locator("#history")).toContainText("Completed");
  await expect(page.locator("#storage-warning")).toContainText("Could not save");
});
