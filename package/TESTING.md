**This is a test version. Reports are welcome, also when everything works.**

- **Windows:** so far it only ran in Wine, where the game did the same as on Linux in every picture that was compared. Nobody has tried it on a real Windows PC yet: graphics drivers, sound and controllers there are unknown. The program isn't signed, so Windows may warn about it: "More info", "Run anyway".
- **Linux and Steam Deck:** the game itself was played on a Steam Deck, but not this package.

**New since v1.0-test3**

- When a save can't be written because the disk is full or the file can't be made, the old save now stays. In v1.0-test3 it could still be lost in these two cases, on every system.

**New since v1.0-test2**

- **Windows: saving works again.** In v1.0-test2 the new save wasn't finished and the old one was deleted.
- In rare cases, parts of the city could be drawn wrongly when many of them were loaded at once.
- Light on the ground could be missing for a moment.
- A few reads and writes outside of tables, some of them already in the original, are gone.

Please [open an issue](https://github.com/Polarrrris/reLCS/issues) and say which system and graphics card you have, what you did and what happened, and attach `log.txt` from the game's folder (`import.txt` if making the game's files failed). Please don't attach game files or the disc image.

**v1.0-test3 之後的新內容**：磁碟已滿或存檔檔案無法建立時，舊存檔會保留（v1.0-test3 在這兩種情況下仍可能弄丟舊存檔，所有系統都一樣）。

**v1.0-test2 之後的新內容**：**修正 Windows 版存檔**（v1.0-test2 的新存檔不會完成，舊存檔還會被刪除）；修正同時載入大量城市區塊時，極少數情況下畫錯的問題；地面燈光不再偶爾短暫消失；修正幾處超出表格範圍的讀寫。

測試版：Windows 版目前只在 Wine 裡測過，還沒有人在真的 Windows 電腦上試過。無論正常或有問題，都歡迎到 [Issues](https://github.com/Polarrrris/reLCS/issues) 回報，請寫上系統、顯示卡、做了什麼、發生什麼，並附上遊戲資料夾裡的 `log.txt`（匯入失敗時附 `import.txt`）。請不要上傳遊戲檔案或光碟映像。

---

