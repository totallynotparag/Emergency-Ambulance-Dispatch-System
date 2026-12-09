const {test,expect}=require('@playwright/test');
const path=require('node:path');
const {pathToFileURL}=require('node:url');
const url=pathToFileURL(path.resolve(__dirname,'../index.html')).href;
test.beforeEach(async({page})=>{await page.goto(url);await page.evaluate(()=>localStorage.clear());await page.reload()});
test('dispatch, complete, persist, export',async({page})=>{
 const errors=[];page.on('pageerror',e=>errors.push(e.message));
 await page.locator('#loc').selectOption('3');await page.locator('#add').click();
 await page.locator('#dispatch').click();await expect(page.locator('#history')).toContainText('In progress');
 await page.reload();await page.locator('#advance').click();await expect(page.locator('#history')).toContainText('Completed');
 const download=page.waitForEvent('download');await page.locator('#export').click();expect((await download).suggestedFilename()).toBe('dispatch_history.csv');expect(errors).toEqual([]);
});
test('mobile layout, theme, keyboard roads',async({page})=>{
 await page.setViewportSize({width:320,height:720});
 expect(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth)).toBeTruthy();
 await page.locator('#theme').click();await page.reload();await expect(page.locator('body')).toHaveClass('light');
 const road=page.locator('[data-road="0"]');await road.focus();await page.keyboard.press('Enter');await expect(road).toHaveAttribute('aria-pressed','true');
});
test('capacity and pending cases',async({page})=>{
 for(let i=0;i<12;i++)await page.locator('#add').click();
 await page.locator('#run').click();await expect(page.locator('#history tr')).toHaveCount(10);await expect(page.locator('#queue [data-cancel]')).toHaveCount(2);
});
