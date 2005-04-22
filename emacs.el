;;; $Id$


(defun my-save-and-compile ()
  (interactive "")
  (save-buffer 0)
  (compile "make"))

(defun my-save-and-compile ()
  (interactive "")
  (save-buffer 0)
  (compile "./pdb2pg.pl"))


(defun my-save-and-compile ()
  (interactive "")
  (save-buffer 0)
  (compile "./to-sbt.pl"))

(defun my-save-and-compile ()
  (interactive "")
  (save-buffer 0)
  (compile "./discrepancy-report.rb"))


(defun my-save-and-compile ()
  (interactive "")
  (save-buffer 0)
  (compile "cd ~/code/inventory/HQ-2005 && /home/nas/code/palm/allmed-inventory/to-sbt.pl"))


;;; end of emacs.el
